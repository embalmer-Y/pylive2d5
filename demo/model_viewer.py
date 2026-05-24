from __future__ import annotations

import argparse
import os
from pathlib import Path
import sys
from typing import Iterable

import glfw
from OpenGL import GL
from PIL import Image


PROJECT_ROOT = Path(__file__).resolve().parents[1]
SRC_ROOT = PROJECT_ROOT / "src"
DEFAULT_MODEL3_PATH = PROJECT_ROOT / "demo" / "resources" / "椿" / "椿.model3.json"
if not DEFAULT_MODEL3_PATH.exists():
    DEFAULT_MODEL3_PATH = PROJECT_ROOT.parent.parent / "Samples" / "Resources" / "Hiyori" / "Hiyori.model3.json"

try:
    from live2d_cubism import Model, ModelBlueprint, Runtime  # type: ignore[attr-defined]  # noqa: E402
except ImportError:
    if str(SRC_ROOT) not in sys.path:
        sys.path.insert(0, str(SRC_ROOT))

    from live2d_cubism import Model, ModelBlueprint, Runtime  # noqa: E402


def _create_gl_texture(path: Path) -> int:
    image = Image.open(path).convert("RGBA")
    # OpenGL texture coordinates are bottom-left based.
    image = image.transpose(Image.FLIP_TOP_BOTTOM)
    data = image.tobytes()

    texture_id = GL.glGenTextures(1)
    GL.glBindTexture(GL.GL_TEXTURE_2D, texture_id)
    GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MIN_FILTER, GL.GL_LINEAR)
    GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, GL.GL_LINEAR)
    GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_WRAP_S, GL.GL_CLAMP_TO_EDGE)
    GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_WRAP_T, GL.GL_CLAMP_TO_EDGE)
    GL.glPixelStorei(GL.GL_UNPACK_ALIGNMENT, 1)
    GL.glTexImage2D(
        GL.GL_TEXTURE_2D,
        0,
        GL.GL_RGBA,
        image.width,
        image.height,
        0,
        GL.GL_RGBA,
        GL.GL_UNSIGNED_BYTE,
        data,
    )
    GL.glBindTexture(GL.GL_TEXTURE_2D, 0)
    return int(texture_id)


def _create_gl_texture_from_image(image: Image.Image) -> int:
    rgba = image.convert("RGBA")
    data = rgba.tobytes()

    texture_id = GL.glGenTextures(1)
    GL.glBindTexture(GL.GL_TEXTURE_2D, texture_id)
    GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MIN_FILTER, GL.GL_LINEAR)
    GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_MAG_FILTER, GL.GL_LINEAR)
    GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_WRAP_S, GL.GL_CLAMP_TO_EDGE)
    GL.glTexParameteri(GL.GL_TEXTURE_2D, GL.GL_TEXTURE_WRAP_T, GL.GL_CLAMP_TO_EDGE)
    GL.glPixelStorei(GL.GL_UNPACK_ALIGNMENT, 1)
    GL.glTexImage2D(
        GL.GL_TEXTURE_2D,
        0,
        GL.GL_RGBA,
        rgba.width,
        rgba.height,
        0,
        GL.GL_RGBA,
        GL.GL_UNSIGNED_BYTE,
        data,
    )
    GL.glBindTexture(GL.GL_TEXTURE_2D, 0)
    return int(texture_id)


def _create_alpha_preview_texture(path: Path) -> int:
    src = Image.open(path).convert("RGBA")
    alpha = src.getchannel("A")
    alpha_rgb = Image.merge("RGBA", (alpha, alpha, alpha, Image.new("L", alpha.size, 255)))
    alpha_rgb = alpha_rgb.transpose(Image.FLIP_TOP_BOTTOM)
    return _create_gl_texture_from_image(alpha_rgb)


def _pick_preview_texture_index(texture_paths: list[Path]) -> int:
    if not texture_paths:
        return 0

    best_index = 0
    best_score = -1.0

    for index, texture_path in enumerate(texture_paths):
        image = Image.open(texture_path).convert("RGBA")
        alpha = image.getchannel("A")

        histogram = alpha.histogram()
        total = float(sum(histogram))
        if total <= 0.0:
            continue

        opaque_ratio = sum(histogram[24:256]) / total
        visible_ratio = sum(histogram[8:256]) / total

        # Prefer textures that contain substantial visible (non-transparent) regions.
        score = visible_ratio * 1.5 + opaque_ratio
        if score > best_score:
            best_score = score
            best_index = index

    return best_index


def _delete_gl_textures(texture_ids: Iterable[int]) -> None:
    ids = [texture_id for texture_id in texture_ids if texture_id > 0]
    if not ids:
        return

    GL.glDeleteTextures(ids)


def _draw_textured_quad(texture_id: int) -> None:
    GL.glEnable(GL.GL_BLEND)
    GL.glBlendFunc(GL.GL_SRC_ALPHA, GL.GL_ONE_MINUS_SRC_ALPHA)
    GL.glEnable(GL.GL_TEXTURE_2D)
    GL.glBindTexture(GL.GL_TEXTURE_2D, texture_id)

    GL.glBegin(GL.GL_TRIANGLE_STRIP)
    GL.glTexCoord2f(0.0, 0.0)
    GL.glVertex2f(-1.0, -1.0)
    GL.glTexCoord2f(1.0, 0.0)
    GL.glVertex2f(1.0, -1.0)
    GL.glTexCoord2f(0.0, 1.0)
    GL.glVertex2f(-1.0, 1.0)
    GL.glTexCoord2f(1.0, 1.0)
    GL.glVertex2f(1.0, 1.0)
    GL.glEnd()

    GL.glBindTexture(GL.GL_TEXTURE_2D, 0)
    GL.glDisable(GL.GL_TEXTURE_2D)
    GL.glDisable(GL.GL_BLEND)


def _draw_checkerboard_background() -> None:
    GL.glDisable(GL.GL_TEXTURE_2D)
    GL.glBegin(GL.GL_QUADS)
    tile = 0.2
    y = -1.0
    row = 0
    while y < 1.0:
        x = -1.0
        col = row
        while x < 1.0:
            if col % 2 == 0:
                GL.glColor3f(0.2, 0.22, 0.24)
            else:
                GL.glColor3f(0.14, 0.16, 0.18)

            GL.glVertex2f(x, y)
            GL.glVertex2f(min(x + tile, 1.0), y)
            GL.glVertex2f(min(x + tile, 1.0), min(y + tile, 1.0))
            GL.glVertex2f(x, min(y + tile, 1.0))
            x += tile
            col += 1
        y += tile
        row += 1
    GL.glEnd()
    GL.glColor3f(1.0, 1.0, 1.0)


def _frame_has_visible_content(framebuffer_width: int, framebuffer_height: int) -> bool:
    if framebuffer_width <= 0 or framebuffer_height <= 0:
        return False

    sample_points = (
        (0.25, 0.25),
        (0.5, 0.25),
        (0.75, 0.25),
        (0.25, 0.5),
        (0.5, 0.5),
        (0.75, 0.5),
        (0.25, 0.75),
        (0.5, 0.75),
        (0.75, 0.75),
    )

    for px, py in sample_points:
        x = int(framebuffer_width * px)
        y = int(framebuffer_height * py)
        rgba = list(GL.glReadPixels(x, y, 1, 1, GL.GL_RGBA, GL.GL_UNSIGNED_BYTE))
        if rgba[0] > 4 or rgba[1] > 4 or rgba[2] > 4:
            return True

    return False


def main() -> int:
    parser = argparse.ArgumentParser(description="OpenGL window demo for rendering a Live2D model.")
    parser.add_argument(
        "model3_path",
        nargs="?",
        default=str(DEFAULT_MODEL3_PATH),
        help="Path to model3.json.",
    )
    parser.add_argument("--width", type=int, default=1280, help="Window width.")
    parser.add_argument("--height", type=int, default=720, help="Window height.")
    parser.add_argument("--scale", type=float, default=1.0, help="Model view scale (MVP).")
    parser.add_argument("--mask-buffers", type=int, default=1, help="Mask render texture count. Use 0 for compatibility mode.")
    parser.add_argument(
        "--disable-blendmode-rt",
        action="store_true",
        help="Disable blend-mode render targets through LIVE2D_CUBISM_DISABLE_BLENDMODE_RT=1 compatibility switch.",
    )
    parser.add_argument("--max-frames", type=int, default=0, help="Exit after N frames (0 means run until window closes).")
    parser.add_argument(
        "--black-frame-threshold",
        type=int,
        default=45,
        help="If realtime output stays visually black for this many frames, auto-fallback to stable texture preview.",
    )
    args = parser.parse_args()

    if args.disable_blendmode_rt:
        os.environ["LIVE2D_CUBISM_DISABLE_BLENDMODE_RT"] = "1"

    blueprint = ModelBlueprint.from_file(args.model3_path)

    if not glfw.init():
        raise RuntimeError("Failed to initialize GLFW.")

    # Cubism OpenGL runtime is more stable with a compatibility-style context.
    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 2)
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)

    window = glfw.create_window(args.width, args.height, "Live2D Model Viewer", None, None)
    if not window:
        glfw.terminate()
        raise RuntimeError("Failed to create GLFW window.")

    glfw.make_context_current(window)
    glfw.swap_interval(1)

    runtime = Runtime()
    model = Model(str(blueprint.manifest_path))
    texture_ids: list[int] = []
    alpha_preview_texture_ids: list[int] = []
    realtime_available = True
    fallback_reason = ""

    try:
        for texture_path in blueprint.assets.textures:
            texture_ids.append(_create_gl_texture(texture_path))
            alpha_preview_texture_ids.append(_create_alpha_preview_texture(texture_path))

        framebuffer_width, framebuffer_height = glfw.get_framebuffer_size(window)

        has_masked_drawables = any(len(indices) > 0 for indices in model.drawable_masks())
        requested_mask_buffers = args.mask_buffers
        if requested_mask_buffers <= 0 and has_masked_drawables:
            # Masked models are typically invisible when mask buffers are disabled.
            requested_mask_buffers = 1
            print("[viewer] model uses clipping masks; auto-switching mask buffers to 1 for visibility.")

        renderer_init_errors: list[str] = []
        tried_mask_buffer_values = [requested_mask_buffers]
        if requested_mask_buffers != 0:
            tried_mask_buffer_values.append(0)

        for mask_buffers in tried_mask_buffer_values:
            try:
                model.create_renderer(framebuffer_width, framebuffer_height, mask_buffers)
                break
            except Exception as exc:
                renderer_init_errors.append(f"mask_buffers={mask_buffers}: {exc}")
        else:
            realtime_available = False
            if renderer_init_errors:
                print("[viewer] realtime renderer init failed:")
                for error in renderer_init_errors:
                    print(f"[viewer]   {error}")

        if not realtime_available:
            if not texture_ids:
                raise RuntimeError("Realtime renderer failed and no texture files are available for fallback preview.")
            preview_index = [min(_pick_preview_texture_index(list(blueprint.assets.textures)), len(texture_ids) - 1)]
            show_alpha_preview = [False]

            def refresh_fallback_title() -> None:
                mode = "Alpha" if show_alpha_preview[0] else "Color"
                glfw.set_window_title(
                    window,
                    f"Live2D Model Viewer - Stable Preview [{mode}] texture {preview_index[0] + 1}/{len(texture_ids)}",
                )

            def fallback_texture_id() -> int:
                index = preview_index[0]
                if show_alpha_preview[0]:
                    return alpha_preview_texture_ids[index]
                return texture_ids[index]

            def on_fallback_key(_: glfw._GLFWwindow, key: int, scancode: int, action: int, mods: int) -> None:
                del scancode, mods
                if action != glfw.PRESS:
                    return
                if key == glfw.KEY_RIGHT:
                    preview_index[0] = (preview_index[0] + 1) % len(texture_ids)
                    refresh_fallback_title()
                elif key == glfw.KEY_LEFT:
                    preview_index[0] = (preview_index[0] - 1) % len(texture_ids)
                    refresh_fallback_title()
                elif key == glfw.KEY_A:
                    show_alpha_preview[0] = not show_alpha_preview[0]
                    refresh_fallback_title()

            glfw.set_key_callback(window, on_fallback_key)
            refresh_fallback_title()

            frame_count = 0
            while not glfw.window_should_close(window):
                w, h = glfw.get_framebuffer_size(window)
                GL.glViewport(0, 0, max(w, 1), max(h, 1))
                GL.glClearColor(0.09, 0.1, 0.13, 1.0)
                GL.glClear(GL.GL_COLOR_BUFFER_BIT)
                _draw_checkerboard_background()
                _draw_textured_quad(fallback_texture_id())

                glfw.swap_buffers(window)
                glfw.poll_events()

                frame_count += 1
                if args.max_frames > 0 and frame_count >= args.max_frames:
                    break

            return 0

            glfw.set_window_title(window, "Live2D Model Viewer - Realtime")

        model.set_renderer_premultiplied_alpha(False)
        model.set_model_color(1.0, 1.0, 1.0, 1.0)
        model.set_renderer_culling(False)

        scale = [float(args.scale)]
        model.set_standard_viewport_mvp(framebuffer_width, framebuffer_height, scale[0])

        expression_names = model.expression_names()
        expression_cursor = [0]
        missing_expression_notice_shown = [False]

        tap_motion_candidates: list[tuple[str, int]] = []
        idle_motion_candidates: list[tuple[str, int]] = []
        for group_name, files in model.motion_files().items():
            group_lower = group_name.lower()
            for motion_index in range(len(files)):
                if "tap" in group_lower or "touch" in group_lower:
                    tap_motion_candidates.append((group_name, motion_index))
                if "idle" in group_lower:
                    idle_motion_candidates.append((group_name, motion_index))

        motion_cursor = [0]

        def notify_missing_expressions() -> None:
            if missing_expression_notice_shown[0]:
                return

            missing_expression_notice_shown[0] = True
            print("[viewer] current model does not define any expressions; right-click expression switching is unavailable.")

        def trigger_expression() -> bool:
            if not expression_names:
                notify_missing_expressions()
                return False

            name = expression_names[expression_cursor[0] % len(expression_names)]
            expression_cursor[0] += 1
            return bool(model.set_expression(name))

        def trigger_tap_motion() -> None:
            if not tap_motion_candidates:
                trigger_expression()
                return

            group_name, motion_index = tap_motion_candidates[motion_cursor[0] % len(tap_motion_candidates)]
            motion_cursor[0] += 1
            model.start_motion(group_name, motion_index, 3)

        model.bind_textures_from_model()

        def on_resize(_: glfw._GLFWwindow, width: int, height: int) -> None:
            model.set_render_target_size(max(width, 1), max(height, 1))
            model.set_standard_viewport_mvp(max(width, 1), max(height, 1), scale[0])

        glfw.set_framebuffer_size_callback(window, on_resize)
        on_resize(window, framebuffer_width, framebuffer_height)

        def on_mouse_button(_: glfw._GLFWwindow, button: int, action: int, mods: int) -> None:
            del mods
            if action != glfw.PRESS:
                return

            if button == glfw.MOUSE_BUTTON_LEFT:
                trigger_tap_motion()
            elif button == glfw.MOUSE_BUTTON_RIGHT:
                trigger_expression()

        if not expression_names:
            notify_missing_expressions()

        def on_scroll(_: glfw._GLFWwindow, xoffset: float, yoffset: float) -> None:
            del xoffset
            scale[0] = max(0.2, min(3.5, scale[0] + float(yoffset) * 0.08))
            fb_w, fb_h = glfw.get_framebuffer_size(window)
            model.set_standard_viewport_mvp(max(fb_w, 1), max(fb_h, 1), scale[0])

        glfw.set_mouse_button_callback(window, on_mouse_button)
        glfw.set_scroll_callback(window, on_scroll)

        previous_time = glfw.get_time()
        frame_count = 0
        black_frame_count = 0

        while not glfw.window_should_close(window):
            now = glfw.get_time()
            delta = max(0.0, now - previous_time)
            previous_time = now

            fb_w, fb_h = glfw.get_framebuffer_size(window)
            GL.glViewport(0, 0, max(fb_w, 1), max(fb_h, 1))
            GL.glClearColor(0.0, 0.0, 0.0, 1.0)
            GL.glClear(GL.GL_COLOR_BUFFER_BIT | GL.GL_DEPTH_BUFFER_BIT)

            cursor_x, cursor_y = glfw.get_cursor_pos(window)
            win_w, win_h = glfw.get_window_size(window)
            if win_w > 0 and win_h > 0:
                drag_x = (cursor_x / win_w) * 2.0 - 1.0
                drag_y = -((cursor_y / win_h) * 2.0 - 1.0)
                model.set_dragging(float(drag_x), float(drag_y))

            if idle_motion_candidates and model.motions_finished:
                idle_group, idle_index = idle_motion_candidates[0]
                model.start_motion(idle_group, idle_index, 1)

            model.update(float(delta))
            model.draw()

            if _frame_has_visible_content(max(fb_w, 1), max(fb_h, 1)):
                black_frame_count = 0
            else:
                black_frame_count += 1
                if black_frame_count >= max(args.black_frame_threshold, 1):
                    realtime_available = False
                    fallback_reason = (
                        f"realtime output stayed black for {black_frame_count} frames; switched to stable preview"
                    )
                    print(f"[viewer] {fallback_reason}")
                    break

            glfw.swap_buffers(window)
            glfw.poll_events()

            frame_count += 1
            if args.max_frames > 0 and frame_count >= args.max_frames:
                break

        if not realtime_available and not glfw.window_should_close(window):
            if not texture_ids:
                raise RuntimeError("Realtime rendering failed and no textures are available for fallback preview.")

            preview_index = [min(_pick_preview_texture_index(list(blueprint.assets.textures)), len(texture_ids) - 1)]
            show_alpha_preview = [False]

            def refresh_fallback_title() -> None:
                mode = "Alpha" if show_alpha_preview[0] else "Color"
                source = "Auto Fallback" if fallback_reason else "Stable Preview"
                glfw.set_window_title(
                    window,
                    f"Live2D Model Viewer - {source} [{mode}] texture {preview_index[0] + 1}/{len(texture_ids)}",
                )

            def fallback_texture_id() -> int:
                index = preview_index[0]
                if show_alpha_preview[0]:
                    return alpha_preview_texture_ids[index]
                return texture_ids[index]

            def on_fallback_key(_: glfw._GLFWwindow, key: int, scancode: int, action: int, mods: int) -> None:
                del scancode, mods
                if action != glfw.PRESS:
                    return
                if key == glfw.KEY_RIGHT:
                    preview_index[0] = (preview_index[0] + 1) % len(texture_ids)
                    refresh_fallback_title()
                elif key == glfw.KEY_LEFT:
                    preview_index[0] = (preview_index[0] - 1) % len(texture_ids)
                    refresh_fallback_title()
                elif key == glfw.KEY_A:
                    show_alpha_preview[0] = not show_alpha_preview[0]
                    refresh_fallback_title()

            glfw.set_key_callback(window, on_fallback_key)
            refresh_fallback_title()

            while not glfw.window_should_close(window):
                w, h = glfw.get_framebuffer_size(window)
                GL.glViewport(0, 0, max(w, 1), max(h, 1))
                GL.glClearColor(0.09, 0.1, 0.13, 1.0)
                GL.glClear(GL.GL_COLOR_BUFFER_BIT)
                _draw_checkerboard_background()
                _draw_textured_quad(fallback_texture_id())

                glfw.swap_buffers(window)
                glfw.poll_events()

                frame_count += 1
                if args.max_frames > 0 and frame_count >= args.max_frames:
                    break

    finally:
        if not realtime_available:
            try:
                _delete_gl_textures(texture_ids)
                _delete_gl_textures(alpha_preview_texture_ids)
            except Exception:
                pass
        try:
            model.delete_renderer()
        except Exception:
            pass
        del model
        runtime.shutdown()
        glfw.destroy_window(window)
        glfw.terminate()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
