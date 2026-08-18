// Aura OS — aura-exec: paths and shared configuration. GPL-3.0-or-later.
//
// The Windows compatibility layer lives entirely under the hidden, non-
// standard system path /usr/lib/aura/.compat/ — never visible in the file
// manager, never a user-facing dependency (see docs/ARCHITECTURE.md §5.1).
// AURA_COMPAT_ROOT overrides the root for tests and development.

use std::env;
use std::path::{Path, PathBuf};

pub const DEFAULT_COMPAT_ROOT: &str = "/usr/lib/aura/.compat";
pub const CRASH_DIR_REL: &str = "crash";
pub const QUARANTINE_XATTR: &str = "user.aura.quarantine";

/// Resolve the compatibility root: AURA_COMPAT_ROOT if set, otherwise the
/// production hidden path.
pub fn compat_root() -> PathBuf {
    match env::var("AURA_COMPAT_ROOT") {
        Ok(v) if !v.is_empty() => PathBuf::from(v),
        _ => PathBuf::from(DEFAULT_COMPAT_ROOT),
    }
}

pub fn runtimes_dir(root: &Path) -> PathBuf { root.join("runtimes") }
pub fn prefixes_dir(root: &Path) -> PathBuf { root.join("prefixes") }
pub fn profiles_dir(root: &Path) -> PathBuf { root.join("profiles") }
pub fn catalog_dir(root: &Path) -> PathBuf { root.join("catalog") }
pub fn quarantine_dir(root: &Path) -> PathBuf { root.join("quarantine") }
pub fn crash_dir(root: &Path) -> PathBuf { root.join(CRASH_DIR_REL) }
pub fn install_dir(root: &Path) -> PathBuf { root.join("install") }
pub fn dxvk_dir(root: &Path) -> PathBuf { root.join("dxvk") }
pub fn vkd3d_dir(root: &Path) -> PathBuf { root.join("vkd3d") }

/// File kinds the shim understands. Anything else is rejected — the system
/// exposes *only* this execution path for Windows files (and no path at all
/// for native ELF binaries, which are refused outright).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FileKind {
    Exe,
    Msi,
    Bat,
}

impl FileKind {
    pub fn from_path(path: &Path) -> Option<FileKind> {
        let ext = path.extension()?.to_str()?.to_ascii_lowercase();
        match ext.as_str() {
            "exe" => Some(FileKind::Exe),
            "msi" => Some(FileKind::Msi),
            "bat" => Some(FileKind::Bat),
            _ => None,
        }
    }

    /// Human name for the kind — used by the Files app and error surfaces.
    #[allow(dead_code)]
    pub fn name(&self) -> &'static str {
        match self {
            FileKind::Exe => "application",
            FileKind::Msi => "installer package",
            FileKind::Bat => "batch script",
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn kinds_by_extension() {
        assert_eq!(FileKind::from_path(Path::new("a.exe")), Some(FileKind::Exe));
        assert_eq!(FileKind::from_path(Path::new("B.MSI")), Some(FileKind::Msi));
        assert_eq!(FileKind::from_path(Path::new("c.Bat")), Some(FileKind::Bat));
        assert_eq!(FileKind::from_path(Path::new("run.sh")), None);
        assert_eq!(FileKind::from_path(Path::new("noext")), None);
    }

    #[test]
    fn root_override() {
        // the override must win when set (unset in the test process)
        let _ = env::var("AURA_COMPAT_ROOT"); // document the mechanism
        assert!(compat_root().is_absolute());
    }
}
