//! Bounded lock-free queues for passing messages between threads
#![deny(unsafe_op_in_unsafe_fn)]
#![warn(missing_docs)]

pub mod cacheline;
mod sync;
