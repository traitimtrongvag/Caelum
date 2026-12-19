#![no_std]
#![allow(internal_features)]
#![feature(lang_items)]

use core::panic::PanicInfo;
use core::sync::atomic::{AtomicU32, Ordering};
use core::cell::UnsafeCell;

pub mod vfs;
pub mod memfs;

#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    loop {}
}

#[lang = "eh_personality"]
extern "C" fn eh_personality() {}

const PAGE_SIZE: u32           = 4096;
const PAGE_POOL_COUNT: u32     = 1024;
const PAGE_POOL_START: u32     = 0x0080_0000;
const PAGE_POOL_END: u32       = PAGE_POOL_START + PAGE_POOL_COUNT * PAGE_SIZE;
const FREE_LIST_CAPACITY: usize = PAGE_POOL_COUNT as usize;

struct PageFreeList {
    pages: UnsafeCell<[u32; FREE_LIST_CAPACITY]>,
    top:   UnsafeCell<usize>,
}

unsafe impl Sync for PageFreeList {}

impl PageFreeList {
    const fn new() -> Self {
        Self {
            pages: UnsafeCell::new([0u32; FREE_LIST_CAPACITY]),
            top:   UnsafeCell::new(0),
        }
    }

    fn push(&self, page_addr: u32) -> bool {
        unsafe {
            let top = self.top.get();
            if *top >= FREE_LIST_CAPACITY {
                return false;
            }
            (*self.pages.get())[*top] = page_addr;
            *top += 1;
            true
        }
    }

    fn pop(&self) -> Option<u32> {
        unsafe {
            let top = self.top.get();
            if *top == 0 {
                return None;
            }
            *top -= 1;
            Some((*self.pages.get())[*top])
        }
    }

    fn contains(&self, page_addr: u32) -> bool {
        unsafe {
            let pages = &*self.pages.get();
            let top = *self.top.get();
            pages[..top].contains(&page_addr)
        }
    }

    fn reset(&self) {
        unsafe { *self.top.get() = 0; }
    }
}

static PAGE_FREE_LIST: PageFreeList = PageFreeList::new();
static ALLOCATED_PAGE_COUNT: AtomicU32 = AtomicU32::new(0);
static NEXT_FREE_PAGE: AtomicU32 = AtomicU32::new(PAGE_POOL_START);

#[no_mangle]
pub extern "C" fn rust_memory_init() {
    ALLOCATED_PAGE_COUNT.store(0, Ordering::Relaxed);
    NEXT_FREE_PAGE.store(PAGE_POOL_START, Ordering::Relaxed);
    PAGE_FREE_LIST.reset();
}

#[no_mangle]
pub extern "C" fn rust_allocate_page() -> u32 {
    if ALLOCATED_PAGE_COUNT.load(Ordering::Relaxed) >= PAGE_POOL_COUNT {
        return 0;
    }

    if let Some(page_addr) = PAGE_FREE_LIST.pop() {
        ALLOCATED_PAGE_COUNT.fetch_add(1, Ordering::Relaxed);
        return page_addr;
    }

    loop {
        let current = NEXT_FREE_PAGE.load(Ordering::Relaxed);
        if current >= PAGE_POOL_END {
            return 0;
        }
        let next = current + PAGE_SIZE;
        if NEXT_FREE_PAGE.compare_exchange(current, next, Ordering::Relaxed, Ordering::Relaxed).is_ok() {
            ALLOCATED_PAGE_COUNT.fetch_add(1, Ordering::Relaxed);
            return current;
        }
    }
}

#[no_mangle]
pub extern "C" fn rust_free_page(page_addr: u32) {
    if page_addr < PAGE_POOL_START || page_addr >= PAGE_POOL_END {
        return;
    }
    if page_addr % PAGE_SIZE != 0 {
        return;
    }
    if page_addr >= NEXT_FREE_PAGE.load(Ordering::Relaxed)
        || ALLOCATED_PAGE_COUNT.load(Ordering::Relaxed) == 0
        || PAGE_FREE_LIST.contains(page_addr) {
        return;
    }
    if !PAGE_FREE_LIST.push(page_addr) {
        return;
    }
    ALLOCATED_PAGE_COUNT.fetch_sub(1, Ordering::Relaxed);
}

#[no_mangle]
pub extern "C" fn rust_get_total_memory() -> u32 {
    PAGE_POOL_COUNT * PAGE_SIZE
}

#[no_mangle]
pub extern "C" fn rust_get_free_memory() -> u32 {
    (PAGE_POOL_COUNT - ALLOCATED_PAGE_COUNT.load(Ordering::Relaxed)) * PAGE_SIZE
}

#[no_mangle]
pub extern "C" fn rust_get_allocated_memory() -> u32 {
    ALLOCATED_PAGE_COUNT.load(Ordering::Relaxed) * PAGE_SIZE
}
