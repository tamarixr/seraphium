use seraphium_gl::sprites;
use std::panic::{AssertUnwindSafe, catch_unwind};
#[unsafe(no_mangle)]
pub extern "C" fn sf_game_renderer_ready() -> u8 {
    catch_unwind(AssertUnwindSafe(|| u8::from(sprites::ready()))).unwrap_or(0)
}
/// # Safety
/// draw points to a valid descriptor satisfying sprites::draw_atlas's contract.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn sf_game_draw_atlas(draw: *const sprites::AtlasDraw) -> u8 {
    if draw.is_null() {
        return 0;
    }
    catch_unwind(AssertUnwindSafe(|| unsafe { sprites::draw_atlas(&*draw) })).unwrap_or(0)
}
/// # Safety
/// quad covers 96 readable packed Cocos vertex bytes; context is owned/current.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn sf_game_draw_sprite(quad: *const u8) -> u8 {
    catch_unwind(AssertUnwindSafe(|| unsafe { sprites::draw_sprite(quad) })).unwrap_or(0)
}
#[unsafe(no_mangle)]
pub extern "C" fn sf_game_forget_atlas(id: u64) {
    let _ = catch_unwind(AssertUnwindSafe(|| sprites::forget(id)));
}
#[unsafe(no_mangle)]
pub extern "C" fn sf_game_renderer_release() {
    let _ = catch_unwind(AssertUnwindSafe(sprites::release));
}
