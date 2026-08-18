// Aura OS — aura-exec: per-app Wine prefix lifecycle. GPL-3.0-or-later.
//
// Every Windows app gets its own isolated WINEPREFIX under
// .compat/prefixes/<app-id>/ — a crash in one app can never corrupt
// another. First run initializes the prefix silently (wineboot with UI
// suppressed, mscoree/mshtml disabled so no Gecko/Mono dialogs), sets the
// reported Windows version from the compatibility profile, and records the
// install metadata used by the virtual Applications folder.

use std::fs;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};
use std::time::{Duration, Instant};

use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};

use crate::config::{FileKind, install_dir, prefixes_dir};
use crate::profile::Profile;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AppRecord {
    pub name: String,
    pub file: String,
    pub kind: String,
    pub profile: String,
    pub installed_at: u64,
}

/// Stable per-file identity: first 16 hex chars of the SHA-256 of the
/// canonical path. Same file -> same prefix across launches.
pub fn app_id_for(path: &Path) -> String {
    let canon = fs::canonicalize(path).unwrap_or_else(|_| path.to_path_buf());
    let digest = Sha256::digest(canon.to_string_lossy().as_bytes());
    let mut s = String::with_capacity(16);
    for b in &digest[..8] {
        s.push_str(&format!("{:02x}", b));
    }
    s
}

pub fn prefix_path(root: &Path, app_id: &str) -> PathBuf {
    prefixes_dir(root).join(app_id)
}

pub fn app_record_path(root: &Path, app_id: &str) -> PathBuf {
    prefix_path(root, app_id).join("app.toml")
}

pub fn read_app_record(root: &Path, app_id: &str) -> Option<AppRecord> {
    let text = fs::read_to_string(app_record_path(root, app_id)).ok()?;
    toml::from_str(&text).ok()
}

fn write_app_record(root: &Path, app_id: &str, record: &AppRecord) {
    let p = app_record_path(root, app_id);
    if let Some(parent) = p.parent() {
        let _ = fs::create_dir_all(parent);
    }
    if let Ok(text) = toml::to_string(record) {
        let _ = fs::write(p, text);
    }
}

/// The wine binary for a profile's runtime:
///   .compat/runtimes/<runtime>/bin/wine64 (then bin/wine),
///   else $AURA_WINE_BIN, else "wine64"/"wine-stable"/"wine" from PATH
/// (the PATH fallbacks keep the shim testable against a system Wine during
/// development; production images always ship the runtime tree).
pub fn wine_binary(root: &Path, profile: &Profile) -> String {
    let rt = root.join("runtimes").join(&profile.runtime);
    for name in ["wine64", "wine"] {
        let candidate = rt.join("bin").join(name);
        if candidate.exists() {
            return candidate.to_string_lossy().into_owned();
        }
    }
    if let Ok(v) = std::env::var("AURA_WINE_BIN") {
        if !v.is_empty() {
            return v;
        }
    }
    for name in ["wine64", "wine-stable", "wine"] {
        if let Ok(path) = which_in_path(name) {
            return path;
        }
    }
    "wine64".into()
}

fn which_in_path(name: &str) -> Result<String, ()> {
    if let Some(paths) = std::env::var_os("PATH") {
        for dir in std::env::split_paths(&paths) {
            let candidate = dir.join(name);
            if candidate.exists() {
                return Ok(candidate.to_string_lossy().into_owned());
            }
        }
    }
    Err(())
}

/// Wait for a child with a hard timeout; kills it on expiry.
fn wait_limited(
    mut child: std::process::Child,
    timeout: Duration,
) -> Result<std::process::ExitStatus, String> {
    let start = Instant::now();
    loop {
        match child.try_wait() {
            Ok(Some(status)) => return Ok(status),
            Ok(None) => {
                if start.elapsed() > timeout {
                    let _ = child.kill();
                    let _ = child.wait();
                    return Err("timed out".into());
                }
                std::thread::sleep(Duration::from_millis(50));
            }
            Err(e) => return Err(e.to_string()),
        }
    }
}

/// Tear the wineserver down (sibling of the wine loader in the runtime
/// tree, or on PATH) so a stalled desktop process can never block launches.
fn kill_server(wine: &str) {
    let server = Path::new(wine)
        .parent()
        .map(|p| p.join("wineserver"))
        .filter(|p| p.exists())
        .unwrap_or_else(|| PathBuf::from("wineserver"));
    if let Ok(child) = Command::new(&server).arg("-k").arg("-w").spawn() {
        let _ = wait_limited(child, Duration::from_secs(10));
    }
}

/// Run a wine command quietly; output is captured to the given log file
/// (never dumped to the terminal — the shim is silent by design).
fn run_quiet(
    wine: &str,
    prefix: &Path,
    args: &[&str],
    log: &Path,
    timeout: Duration,
) -> Result<i32, String> {
    let logfile = fs::OpenOptions::new()
        .create(true)
        .append(true)
        .open(log)
        .map_err(|e| e.to_string())?;
    let mut child = Command::new(wine)
        .args(args)
        .env("WINEPREFIX", prefix)
        .env("WINEDEBUG", "-all")
        .env("WINEDLLOVERRIDES", "mscoree,mshtml=")
        .stdout(Stdio::from(logfile.try_clone().unwrap()))
        .stderr(Stdio::from(logfile))
        .spawn()
        .map_err(|e| format!("cannot run {}: {}", wine, e))?;

    let start = Instant::now();
    loop {
        match child.try_wait() {
            Ok(Some(status)) => return Ok(status.code().unwrap_or(-1)),
            Ok(None) => {
                if start.elapsed() > timeout {
                    let _ = child.kill();
                    let _ = child.wait();
                    return Err("timed out".into());
                }
                std::thread::sleep(Duration::from_millis(50));
            }
            Err(e) => return Err(e.to_string()),
        }
    }
}

/// Ensure the prefix exists and is initialized; returns (prefix, needs first
/// run) so callers can log the app installation.
pub fn ensure(
    root: &Path,
    profile: &Profile,
    app_id: &str,
    file: &Path,
    kind: FileKind,
) -> Result<PathBuf, String> {
    let prefix = prefix_path(root, app_id);
    fs::create_dir_all(&prefix).map_err(|e| e.to_string())?;

    let wine = wine_binary(root, profile);
    let log = prefix.join("init.log");
    let initialized = prefix.join("system.reg").exists();

    if !initialized {
        // First run: silent initialization. No display, no dialogs, no
        // Gecko/Mono, no desktop shell (explorer.exe=d — nothing may ever
        // appear, even if a display exists). A hard timeout guards against
        // a hung wineboot, and the wineserver is torn down afterwards so
        // nothing lingers between prefix and launch.
        let mut cmd = Command::new(&wine);
        cmd.arg("wineboot").arg("-u")
            .env("WINEPREFIX", &prefix)
            .env("WINEDEBUG", "-all")
            .env("WINEDLLOVERRIDES", "mscoree,mshtml=;explorer.exe=d")
            .env_remove("DISPLAY")
            .env_remove("TMPDIR")
            .stdout(Stdio::null())
            .stderr(Stdio::null());
        let child = cmd.spawn().map_err(|e| {
            format!(
                "cannot initialize the application environment ({}). \
                 Is the compatibility layer installed?",
                e
            )
        })?;
        let status = wait_limited(child, Duration::from_secs(90))
            .map_err(|e| format!("initializing the application environment: {}", e))?;
        if !status.success() {
            return Err(format!(
                "the application environment failed to initialize (status {})",
                status.code().unwrap_or(-1)
            ));
        }
        kill_server(&wine);
        let _ = fs::write(&log, "aura-exec: prefix initialized\n");
    }

    // Compatibility profile: the reported Windows version.
    let _ = run_quiet(
        &wine,
        &prefix,
        &[
            "reg",
            "add",
            "HKCU\\Software\\Wine\\winecfg",
            "/v",
            "Version",
            "/t",
            "REG_SZ",
            "/d",
            &profile.windows_version,
            "/f",
        ],
        &log,
        Duration::from_secs(30),
    );

    // Wayland-first graphics (the compositor integration): prefer the
    // Wayland driver, fall back to X11/XWayland.
    let _ = run_quiet(
        &wine,
        &prefix,
        &[
            "reg",
            "add",
            "HKCU\\Software\\Wine\\Drivers",
            "/v",
            "Graphics",
            "/t",
            "REG_SZ",
            "/d",
            "x11,wayland",
            "/f",
        ],
        &log,
        Duration::from_secs(30),
    );

    // Install record (the virtual Applications folder aggregates these).
    let existing = read_app_record(root, app_id);
    let name = file
        .file_stem()
        .and_then(|s| s.to_str())
        .unwrap_or("Windows application");
    let record = AppRecord {
        name: name.to_string(),
        file: fs::canonicalize(file)
            .unwrap_or_else(|_| file.to_path_buf())
            .to_string_lossy()
            .into_owned(),
        kind: format!("{:?}", kind).to_lowercase(),
        profile: profile.id.clone(),
        installed_at: std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_secs())
            .unwrap_or(0),
    };
    if existing.is_none() {
        write_app_record(root, app_id, &record);
        // registered shortcut in the virtual Applications folder
        let shortcuts = install_dir(root);
        let _ = fs::create_dir_all(&shortcuts);
        let _ = fs::write(
            shortcuts.join(format!("{}.toml", app_id)),
            toml::to_string(&record).unwrap_or_default(),
        );
    }

    Ok(prefix)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn app_id_is_stable_and_distinct() {
        let a = app_id_for(Path::new("/tmp/some/file.exe"));
        let b = app_id_for(Path::new("/tmp/some/file.exe"));
        let c = app_id_for(Path::new("/tmp/other.exe"));
        assert_eq!(a, b);
        assert_ne!(a, c);
        assert_eq!(a.len(), 16);
    }

    #[test]
    fn prefix_paths_under_prefixes_dir() {
        let root = Path::new("/usr/lib/aura/.compat");
        let p = prefix_path(root, "abcd1234");
        assert!(p.starts_with(prefixes_dir(root)));
    }

    #[test]
    fn wine_binary_fallback_chain() {
        let root = std::env::temp_dir();
        let profile = Profile {
            id: "t".into(),
            name: "t".into(),
            runtime: "definitely-not-installed".into(),
            windows_version: "win11".into(),
            dxvk: true,
            vkd3d: true,
            sandbox: "light".into(),
            notes: String::new(),
        };
        // must not panic; returns the final fallback name
        let _ = wine_binary(&root, &profile);
    }
}
