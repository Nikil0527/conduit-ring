//! Cache line padding

use std::ops::{Deref, DerefMut};

/// Aligns a value to its own 64 byte cache line so it can't false-share with neighbors
#[repr(align(64))]
pub struct CachePadded<T> {
    value: T,
}

impl<T> CachePadded<T> {
    /// Wraps a value in its own cache line
    pub const fn new(value: T) -> Self {
        Self { value }
    }
}

impl<T> Deref for CachePadded<T> {
    type Target = T;

    fn deref(&self) -> &T {
        &self.value
    }
}

impl<T> DerefMut for CachePadded<T> {
    fn deref_mut(&mut self) -> &mut T {
        &mut self.value
    }
}

#[cfg(test)]
mod tests {
    use super::CachePadded;
    use std::mem::{align_of, size_of};

    #[test]
    fn rounds_up_to_whole_lines() {
        assert_eq!(align_of::<CachePadded<u8>>(), 64);
        assert_eq!(size_of::<CachePadded<u8>>(), 64);
        assert_eq!(size_of::<CachePadded<[u8; 65]>>(), 128);
    }

    #[test]
    fn derefs_to_inner_value() {
        let mut p = CachePadded::new(5u64);
        *p += 1;
        assert_eq!(*p, 6);
    }
}
