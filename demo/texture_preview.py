from __future__ import annotations

import argparse
from pathlib import Path
import sys

import glfw
from OpenGL import GL
from PIL import Image


PROJECT_ROOT = Path(__file__).resolve().parents[1]
SRC_ROOT = PROJECT_ROOT / "src"
DEFAULT_MODEL3_PATH = PROJECT_ROOT / "demo" / "resources" / "椿" / "椿.model3.json"
if not DEFAULT_MODEL3_PATH.exists():
    DEFAULT_MODEL3_PATH = PROJECT_ROOT.parent.parent / "Samples" / "Resources" / "Hiyori" / "Hiyori.model3.json"

if str(SRC_ROOT) not in sys.path:
    sys.path.insert(0, str(SRC_ROOT))

from live2d_cubism import ModelBlueprint  # noqa: E402


def _create_gl_texture(path: Path) -> int:
    image = Image.open(path).convert("RGBA")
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


def _draw_textured_quad(texture_id: int) -> None:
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


def main() -> int:
    parser = argparse.ArgumentParser(description="Preview the first texture of a Live2D model in a GLFW window.")
    parser.add_argument(
        "model3_path",
        nargs="?",
        default=str(DEFAULT_MODEL3_PATH),
        help="Path to model3.json.",
    )
    parser.add_argument("--width", type=int, default=960)
    parser.add_argument("--height", type=int, default=960)
    parser.add_argument("--max-frames", type=int, default=0)
    args = parser.parse_args()

    blueprint = ModelBlueprint.from_file(args.model3_path)
    if not blueprint.assets.textures:
        raise RuntimeError("No texture files found in model assets.")

    if not glfw.init():
        raise RuntimeError("Failed to initialize GLFW.")

    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 2)
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 1)

    window = glfw.create_window(args.width, args.height, "Live2D Texture Preview", None, None)
    if not window:
        glfw.terminate()
        raise RuntimeError("Failed to create GLFW window.")

    glfw.make_context_current(window)
    glfw.swap_interval(1)

    texture_id = 0
    try:
        texture_id = _create_gl_texture(blueprint.assets.textures[0])

        frame_count = 0
        while not glfw.window_should_close(window):
            w, h = glfw.get_framebuffer_size(window)
            GL.glViewport(0, 0, max(w, 1), max(h, 1))
            GL.glClearColor(0.09, 0.1, 0.13, 1.0)
            GL.glClear(GL.GL_COLOR_BUFFER_BIT)

            _draw_textured_quad(texture_id)

            glfw.swap_buffers(window)
            glfw.poll_events()

            frame_count += 1
            if args.max_frames > 0 and frame_count >= args.max_frames:
                break
    finally:
        if texture_id:
            GL.glDeleteTextures([texture_id])
        glfw.destroy_window(window)
        glfw.terminate()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
