// Aura OS — aura-exec: launch plan construction. GPL-3.0-or-later.
//
// Assembles the exact Wine invocation for a Windows file: per-app prefix,
// silent environment (WINEDEBUG=-all, no Gecko/Mono), DXVK/VKD3D
// DLL overrides from the compatibility profile, per-app state caches, and
// the sandbox wrapper. aura-exec does NOT link against Wine — it executes
// the Wine loader as a separate process (LGPL boundary, see LEGAL.md).

use std::path::Path;

use crate::config::{dxvk_dir, vkd3d_dir, FileKind};
use crate::profile::Profile;

pub struct Plan {
    pub argv: Vec<String>,
    pub env: Vec<(String, String)>,
}

/// D3D translation overrides per profile (dxvk -> D3D9/10/11; vkd3d ->
/// D3D11/12; when both are on, DXVK owns D3D9 and VKD3D owns D3D11/12+DXGI
/// — the standard coexistence convention).
fn graphics_overrides(profile: &Profile) -> String {
    let mut parts: Vec<&str> = vec!["mscoree,mshtml="]; // no Gecko/Mono ever
    match (profile.dxvk, profile.vkd3d) {
        (true, true) => {
            parts.push("d3d9=n;b");
            parts.push("d3d11=n;b");
            parts.push("d3d12=n;b");
            parts.push("dxgi=n;b");
        }
        (true, false) => {
            parts.push("d3d9,d3d10core,d3d11,dxgi=n;b");
        }
        (false, true) => {
            parts.push("d3d11,d3d12,dxgi=n;b");
        }
        (false, false) => {}
    }
    parts.join(",")
}

pub fn plan(
    root: &Path,
    profile: &Profile,
    kind: FileKind,
    file: &Path,
    prefix: &Path,
    pass_args: &[String],
) -> Result<Plan, String> {
    let wine = crate::prefix::wine_binary(root, profile);

    let mut argv = vec![wine.clone()];
    match kind {
        FileKind::Exe => argv.push(file.to_string_lossy().into_owned()),
        FileKind::Msi => {
            argv.push("msiexec".into());
            argv.push("/i".into());
            argv.push(file.to_string_lossy().into_owned());
        }
        FileKind::Bat => {
            argv.push("cmd".into());
            argv.push("/c".into());
            argv.push(file.to_string_lossy().into_owned());
        }
    }
    argv.extend(pass_args.iter().cloned());

    let mut env = vec![
        ("WINEPREFIX".to_string(), prefix.to_string_lossy().into_owned()),
        ("WINEDEBUG".to_string(), "-all".to_string()),
        ("WINEDLLOVERRIDES".to_string(), graphics_overrides(profile)),
        // the app runs inside its own sandboxed prefix — its user data
        // lives there, never in the real home
        ("WINEFSYNC".to_string(), "1".to_string()),
    ];
    if profile.dxvk {
        let cache = prefix.join("dxvk-cache");
        let _ = std::fs::create_dir_all(&cache);
        env.push((
            "DXVK_STATE_CACHE_PATH".to_string(),
            cache.to_string_lossy().into_owned(),
        ));
        let conf = dxvk_dir(root).join("dxvk.conf");
        if conf.exists() {
            env.push((
                "DXVK_CONFIG_FILE".to_string(),
                conf.to_string_lossy().into_owned(),
            ));
        }
    }
    if profile.vkd3d {
        let cache = prefix.join("vkd3d-cache");
        let _ = std::fs::create_dir_all(&cache);
        env.push((
            "VKD3D_SHADER_CACHE_PATH".to_string(),
            cache.to_string_lossy().into_owned(),
        ));
        let conf = vkd3d_dir(root).join("vkd3d.conf");
        if conf.exists() {
            env.push((
                "VKD3D_CONFIG_FILE".to_string(),
                conf.to_string_lossy().into_owned(),
            ));
        }
    }

    // Sandbox wrapper (light = default namespace mounts; strict = + net/pid
    // isolation). The wrapper runs the command directly when bubblewrap is
    // absent (documented in the prefix log).
    if profile.sandbox != "none" {
        let wrapper = root
            .parent()
            .unwrap_or(root)
            .parent()
            .unwrap_or(root)
            .join("scripts")
            .join("aura-sandbox.sh");
        // compat layer ships scripts/ next to .compat:
        //   /usr/lib/aura/.compat -> scripts at /usr/lib/aura/scripts
        let wrapper_alt = root.join("scripts").join("aura-sandbox.sh");
        let script = if wrapper.exists() {
            wrapper
        } else {
            wrapper_alt
        };
        if script.exists() {
            let mut sandboxed = vec![
                script.to_string_lossy().into_owned(),
                profile.sandbox.clone(),
                prefix.to_string_lossy().into_owned(),
            ];
            sandboxed.extend(argv);
            argv = sandboxed;
        }
    }

    Ok(Plan { argv, env })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn prof(dxvk: bool, vkd3d: bool) -> Profile {
        Profile {
            id: "t".into(),
            name: "t".into(),
            runtime: "wine-11.0".into(),
            windows_version: "win11".into(),
            dxvk,
            vkd3d,
            sandbox: "none".into(),
            notes: String::new(),
        }
    }

    #[test]
    fn override_matrix() {
        // both: dxvk takes d3d9, vkd3d takes 11/12+dxgi
        let o = graphics_overrides(&prof(true, true));
        assert!(o.contains("mscoree,mshtml="));
        assert!(o.contains("d3d9=n;b") && o.contains("d3d12=n;b"));
        // dxvk only
        let o = graphics_overrides(&prof(true, false));
        assert!(o.contains("d3d9,d3d10core,d3d11,dxgi=n;b"));
        // vkd3d only
        let o = graphics_overrides(&prof(false, true));
        assert!(o.contains("d3d11,d3d12,dxgi=n;b"));
        // none
        assert_eq!(graphics_overrides(&prof(false, false)), "mscoree,mshtml=");
    }

    #[test]
    fn commands_per_kind() {
        let root = std::env::temp_dir();
        let p = prof(true, true);
        let exe = plan(
            &root,
            &p,
            FileKind::Exe,
            Path::new("/x/app.exe"),
            Path::new("/prefixes/a"),
            &["--flag".into()],
        )
        .unwrap();
        assert!(exe.argv[1].ends_with("app.exe"));
        assert_eq!(exe.argv.last().unwrap(), "--flag");

        let msi = plan(
            &root,
            &p,
            FileKind::Msi,
            Path::new("/x/p.msi"),
            Path::new("/prefixes/a"),
            &[],
        )
        .unwrap();
        assert!(msi.argv.contains(&"msiexec".to_string()));
        assert!(msi.argv.contains(&"/i".to_string()));

        let bat = plan(
            &root,
            &p,
            FileKind::Bat,
            Path::new("/x/s.bat"),
            Path::new("/prefixes/a"),
            &[],
        )
        .unwrap();
        assert!(bat.argv.contains(&"cmd".to_string()));
        assert!(bat.argv.contains(&"/c".to_string()));

        assert!(exe
            .env
            .iter()
            .any(|(k, v)| k == "WINEPREFIX" && v == "/prefixes/a"));
        assert!(exe
            .env
            .iter()
            .any(|(k, v)| k == "DXVK_STATE_CACHE_PATH" && v.ends_with("dxvk-cache")));
        assert!(exe
            .env
            .iter()
            .any(|(k, _)| k == "VKD3D_SHADER_CACHE_PATH"));
    }
}
