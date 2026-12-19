//! Virtual filesystem overlay for Jagged Alliance 2: Unfinished Business (JA2:UB / JA2.5).
//!
//! Maps vanilla JA2 binary resource paths onto their UB equivalents when present in the
//! underlying vanilla data layers.

use std::collections::BTreeSet;
use std::fmt;
use std::io;
use std::sync::Arc;

use crate::unicode::Nfc;
use crate::vfs::{VfsFile, VfsLayer};

/// Pairs of `(vanilla_path, ub_path)` redirected when running Unfinished Business data.
const UB_FILE_ALIASES: &[(&str, &str)] = &[
    ("binarydata/prof.dat", "binarydata/ja25prof.dat"),
    ("binarydata/itemdesc.edt", "binarydata/itmdsc25.edt"),
    ("binarydata/aimpol.edt", "binarydata/aimpol25.edt"),
    ("binarydata/quests.edt", "binarydata/quests25.edt"),
    ("binarydata/ris.edt", "binarydata/ris25.edt"),
    ("binarydata/imptext.edt", "binarydata/imptxt25.edt"),
];

/// A VFS layer that redirects specific vanilla JA2 resource paths to their
/// JA2: Unfinished Business (`*25.*` / `ja25*`) equivalents in the underlying layers.
#[derive(Debug)]
pub struct UbAliasFs {
    /// Underlying vanilla layers (ordered from highest to lowest priority).
    layers: Vec<Arc<dyn VfsLayer + Send + Sync>>,
}

impl UbAliasFs {
    /// Creates a new UB alias overlay backed by the given vanilla VFS layers.
    pub fn new(layers: Vec<Arc<dyn VfsLayer + Send + Sync>>) -> Arc<UbAliasFs> {
        Arc::new(UbAliasFs { layers })
    }

    fn resolve_alias(file_path: &Nfc) -> Option<Nfc> {
        let normalized = file_path.as_str().trim_start_matches('/');
        for (vanilla, ub) in UB_FILE_ALIASES {
            if normalized == *vanilla {
                return Some(Nfc::caseless_path(ub));
            }
        }
        None
    }
}

impl VfsLayer for UbAliasFs {
    fn open(&self, file_path: &Nfc) -> io::Result<Box<dyn VfsFile>> {
        let Some(target) = Self::resolve_alias(file_path) else {
            return Err(io::ErrorKind::NotFound.into());
        };
        for layer in &self.layers {
            match layer.open(&target) {
                Ok(file) => return Ok(file),
                Err(err) if err.kind() == io::ErrorKind::NotFound => continue,
                Err(err) => return Err(err),
            }
        }
        Err(io::ErrorKind::NotFound.into())
    }

    fn exists(&self, file_path: &Nfc) -> io::Result<bool> {
        let Some(target) = Self::resolve_alias(file_path) else {
            return Ok(false);
        };
        for layer in &self.layers {
            if layer.exists(&target)? {
                return Ok(true);
            }
        }
        Ok(false)
    }

    fn read_dir(&self, _file_path: &Nfc) -> io::Result<BTreeSet<Nfc>> {
        Err(io::ErrorKind::NotFound.into())
    }
}

impl fmt::Display for UbAliasFs {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str("UbAliasFs { JA2: Unfinished Business resource aliases }")
    }
}

#[cfg(test)]
mod tests {
    use std::io::Read;

    use tempfile::tempdir;

    use crate::unicode::Nfc;
    use crate::vfs::VfsLayer;
    use crate::vfs::dir::DirFs;
    use crate::vfs::ub::UbAliasFs;

    #[test]
    fn redirects_ub_binarydata_aliases() {
        let dir = tempdir().expect("tempdir");
        let binary_dir = dir.path().join("BinaryData");
        std::fs::create_dir_all(&binary_dir).expect("create BinaryData");
        std::fs::write(binary_dir.join("JA25PROF.DAT"), b"ub-prof").expect("write JA25PROF.DAT");
        std::fs::write(binary_dir.join("PROF.DAT"), b"vanilla-prof").expect("write PROF.DAT");

        let dir_fs = DirFs::new(dir.path()).expect("DirFs");
        let alias_fs = UbAliasFs::new(vec![dir_fs]);

        assert!(alias_fs.exists(&Nfc::caseless_path("binarydata/prof.dat")).unwrap());
        let mut buf = String::new();
        alias_fs
            .open(&Nfc::caseless_path("binarydata/prof.dat"))
            .unwrap()
            .read_to_string(&mut buf)
            .unwrap();
        assert_eq!(buf, "ub-prof");

        assert!(!alias_fs.exists(&Nfc::caseless_path("binarydata/ja2set.dat")).unwrap());
    }
}
