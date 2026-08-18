// Aura OS — aura-exec: Compatibility Profiles. GPL-3.0-or-later.
//
// A profile = Wine runtime + reported Windows version + DXVK/VKD3D toggles
// + sandbox level — the Aura equivalent of "Run in compatibility mode".
// Profiles ship as TOML in /usr/lib/aura/.compat/profiles/; per-app
// overrides live in each app's install record (prefixes/<id>/app.toml).

use std::fs;
use std::path::Path;

use serde::Deserialize;

use crate::config::profiles_dir;

#[derive(Debug, Clone, Deserialize)]
pub struct Profile {
    pub id: String,
    pub name: String,
    /// Runtime directory under .compat/runtimes/ (e.g. "wine-11.0").
    pub runtime: String,
    /// Windows version reported to applications ("win7"…"win11").
    #[serde(default = "default_windows_version")]
    pub windows_version: String,
    /// D3D9-11 -> Vulkan via DXVK.
    #[serde(default = "default_true")]
    pub dxvk: bool,
    /// D3D12 (and D3D11) -> Vulkan via VKD3D-Proton.
    #[serde(default = "default_true")]
    pub vkd3d: bool,
    /// none | light | strict
    #[serde(default = "default_sandbox")]
    pub sandbox: String,
    /// Shown in the compatibility-mode picker (Settings, App Center).
    #[serde(default)]
    #[allow(dead_code)]
    pub notes: String,
}

fn default_windows_version() -> String { "win11".into() }
fn default_true() -> bool { true }
fn default_sandbox() -> String { "light".into() }

impl Profile {
    pub fn load_all(root: &Path) -> Result<Vec<Profile>, String> {
        let dir = profiles_dir(root);
        let mut out = Vec::new();
        let entries = match fs::read_dir(&dir) {
            Ok(e) => e,
            Err(_) => {
                return Err(format!(
                    "no compatibility profiles in {} — is the compat layer installed?",
                    dir.display()
                ))
            }
        };
        for entry in entries.flatten() {
            let path = entry.path();
            if path.extension().and_then(|e| e.to_str()) != Some("toml") {
                continue;
            }
            let text = fs::read_to_string(&path)
                .map_err(|e| format!("{}: {}", path.display(), e))?;
            let profile: Profile = toml::from_str(&text)
                .map_err(|e| format!("{}: {}", path.display(), e))?;
            out.push(profile);
        }
        out.sort_by(|a, b| a.id.cmp(&b.id));
        Ok(out)
    }

    pub fn by_id(root: &Path, id: &str) -> Result<Profile, String> {
        let all = Profile::load_all(root)?;
        all.into_iter()
            .find(|p| p.id == id)
            .ok_or_else(|| format!("no compatibility profile named '{}'", id))
    }

    /// Default profile for a file kind when nothing else applies.
    pub fn default_for(root: &Path, kind: crate::config::FileKind) -> Result<Profile, String> {
        let all = Profile::load_all(root)?;
        let want = match kind {
            crate::config::FileKind::Msi => "installer",
            crate::config::FileKind::Bat => "script",
            crate::config::FileKind::Exe => "default",
        };
        // prefer an id containing the role word, else the first profile
        all.iter()
            .find(|p| p.id.contains(want))
            .or_else(|| all.first())
            .cloned()
            .ok_or_else(|| "no compatibility profiles installed".into())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn write_profiles(root: &Path) {
        let dir = profiles_dir(root);
        fs::create_dir_all(&dir).unwrap();
        fs::write(
            dir.join("wine-11-default.toml"),
            r#"
id = "wine-11-default"
name = "Standard"
runtime = "wine-11.0"
windows_version = "win11"
dxvk = true
vkd3d = true
sandbox = "light"
"#,
        )
        .unwrap();
        fs::write(
            dir.join("installer.toml"),
            r#"
id = "installer"
name = "Installer"
runtime = "wine-11.0"
windows_version = "win10"
dxvk = false
vkd3d = false
sandbox = "light"
"#,
        )
        .unwrap();
        fs::write(
            dir.join("legacy-win7.toml"),
            r#"
id = "legacy-win7"
name = "Legacy (Windows 7)"
runtime = "wine-11.0"
windows_version = "win7"
dxvk = false
vkd3d = false
sandbox = "strict"
notes = "For software from the Windows 7 era."
"#,
        )
        .unwrap();
    }

    #[test]
    fn load_and_resolve() {
        let dir = std::env::temp_dir().join(format!("aura-prof-{}", std::process::id()));
        let _ = fs::remove_dir_all(&dir);
        fs::create_dir_all(&dir).unwrap();
        write_profiles(&dir);

        let all = Profile::load_all(&dir).unwrap();
        assert_eq!(all.len(), 3);

        let p = Profile::by_id(&dir, "legacy-win7").unwrap();
        assert_eq!(p.windows_version, "win7");
        assert!(!p.dxvk && p.sandbox == "strict");

        let d = Profile::default_for(&dir, crate::config::FileKind::Exe).unwrap();
        assert!(d.id.contains("default"));
        let i = Profile::default_for(&dir, crate::config::FileKind::Msi).unwrap();
        assert_eq!(i.id, "installer");

        assert!(Profile::by_id(&dir, "nope").is_err());
        let _ = fs::remove_dir_all(&dir);
    }
}
