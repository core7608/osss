// Aura OS — aura-exec: App Guard (Gatekeeper equivalent). GPL-3.0-or-later.
//
// Files that arrive from the network or removable media carry a quarantine
// xattr (user.aura.quarantine) written by the downloader (Files app, App
// Center, browser shim). aura-exec refuses to run a quarantined file until
// the user approves it: interactively on the controlling terminal when one
// exists (the compositor-native dialog arrives with the system apps), or
// via --yes. Approvals are recorded per file hash.

use std::fs;
use std::io::{BufRead, Write};
use std::os::unix::ffi::OsStrExt;
use std::path::Path;

use crate::config::{quarantine_dir, QUARANTINE_XATTR};

/// Query-only helper used by the downloader (Files app / App Center).
#[allow(dead_code)]
pub fn has_quarantine(path: &Path) -> bool {
    get_quarantine(path).is_some()
}

pub fn get_quarantine(path: &Path) -> Option<String> {
    let cpath = std::ffi::CString::new(path.as_os_str().as_bytes()).ok()?;
    let name = std::ffi::CString::new(QUARANTINE_XATTR).unwrap();
    let mut buf = vec![0u8; 512];
    let n = unsafe {
        libc::getxattr(
            cpath.as_ptr(),
            name.as_ptr(),
            buf.as_mut_ptr() as *mut libc::c_void,
            buf.len(),
        )
    };
    if n <= 0 {
        return None;
    }
    buf.truncate(n as usize);
    String::from_utf8(buf).ok()
}

/// Written by the downloader (Files app, App Center) when a file arrives
/// from the network; the shim only checks. Marking is exercised by tests.
#[allow(dead_code)]
pub fn set_quarantine(path: &Path, origin: &str) -> std::io::Result<()> {
    let cpath = std::ffi::CString::new(path.as_os_str().as_bytes()).unwrap();
    let name = std::ffi::CString::new(QUARANTINE_XATTR).unwrap();
    let value = format!("origin={};date={}", origin, now_unix());
    let r = unsafe {
        libc::setxattr(
            cpath.as_ptr(),
            name.as_ptr(),
            value.as_ptr() as *const libc::c_void,
            value.len(),
            0,
        )
    };
    if r == 0 {
        Ok(())
    } else {
        Err(std::io::Error::last_os_error())
    }
}

fn now_unix() -> u64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0)
}

fn file_hash(path: &Path) -> Option<String> {
    use sha2::{Digest, Sha256};
    let data = fs::read(path).ok()?;
    let digest = Sha256::digest(&data);
    Some(hex(&digest))
}

fn hex(bytes: &[u8]) -> String {
    bytes.iter().map(|b| format!("{:02x}", b)).collect()
}

fn approved_path(root: &Path, path: &Path) -> Option<std::path::PathBuf> {
    let dir = quarantine_dir(root).join("approved");
    let _ = fs::create_dir_all(&dir);
    file_hash(path).map(|h| dir.join(format!("{}.approved", h)))
}

pub fn is_approved(root: &Path, path: &Path) -> bool {
    approved_path(root, path)
        .map(|p| p.exists())
        .unwrap_or(false)
}

pub fn approve(root: &Path, path: &Path) -> bool {
    match approved_path(root, path) {
        Some(p) => fs::write(p, format!("{}\n", now_unix())).is_ok(),
        None => false,
    }
}

/// Policy decision for a file about to run. `yes` = user pre-approved.
/// Returns Ok(()) to proceed, Err(friendly message) to refuse.
pub fn check(root: &Path, path: &Path, yes: bool, name: &str) -> Result<(), String> {
    if is_approved(root, path) {
        return Ok(());
    }
    let origin = match get_quarantine(path) {
        Some(o) => o,
        None => return Ok(()), // not quarantined: nothing to check
    };
    if yes {
        approve(root, path);
        return Ok(());
    }

    // A controlling terminal? Ask there (the macOS-style dialog arrives with
    // the system apps; this is the shim's own gate).
    let mut tty = fs::OpenOptions::new()
        .read(true)
        .write(true)
        .open("/dev/tty")
        .ok();
    if let Some(t) = tty.as_mut() {
        let _ = write!(t, "\nAura OS: \"{}\" was downloaded from the internet ({}).\n", name, origin);
        let _ = write!(t, "Are you sure you want to open it? [y/N] ");
        let _ = t.flush();
        let mut line = String::new();
        if let Ok(stdin) = std::fs::File::open("/dev/tty") {
            let mut reader = std::io::BufReader::new(stdin);
            if reader.read_line(&mut line).is_ok()
                && matches!(line.trim().to_ascii_lowercase().as_str(), "y" | "yes")
            {
                approve(root, path);
                return Ok(());
            }
        }
        return Err("not opened (cancelled by the user)".into());
    }

    Err(format!(
        "this file was downloaded from the internet and has not been approved \
         (App Guard). Approve it to open (see Aura OS Help), or run again with --yes."
    ))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn unquarantined_runs() {
        let dir = std::env::temp_dir().join(format!("aura-q-{}", std::process::id()));
        let _ = fs::remove_dir_all(&dir);
        fs::create_dir_all(&dir).unwrap();
        let f = dir.join("plain.exe");
        fs::write(&f, b"MZ..").unwrap();
        assert!(check(&dir, &f, false, "plain").is_ok());
        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn quarantined_refused_then_approved() {
        let dir = std::env::temp_dir().join(format!("aura-q2-{}", std::process::id()));
        let _ = fs::remove_dir_all(&dir);
        fs::create_dir_all(&dir).unwrap();
        let f = dir.join("downloaded.exe");
        fs::write(&f, b"MZ..").unwrap();
        if set_quarantine(&f, "https://example.com/dl").is_ok() {
            assert!(has_quarantine(&f));
            // without approval and no tty: refused
            assert!(check(&dir, &f, false, "downloaded").is_err());
            // with --yes: approved and allowed
            assert!(check(&dir, &f, true, "downloaded").is_ok());
            // and now allowed even without --yes
            assert!(check(&dir, &f, false, "downloaded").is_ok());
        } else {
            eprintln!("(xattr unsupported here — quarantine roundtrip skipped)");
        }
        let _ = fs::remove_dir_all(&dir);
    }
}
