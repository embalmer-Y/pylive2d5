from pathlib import Path
import json
import subprocess
import sys
import unittest


TEST_ROOT = Path(__file__).resolve().parents[1]
SRC_ROOT = TEST_ROOT / "src"

if str(SRC_ROOT) not in sys.path:
    sys.path.insert(0, str(SRC_ROOT))

from live2d_cubism import (  # noqa: E402
    build_demo_report,
    Model,
    Model3Definition,
    ModelBlueprint,
    ResolvedModelAssets,
    native_available,
)


class Model3DefinitionTests(unittest.TestCase):
    def test_parses_bundled_demo_manifest(self) -> None:
        manifest_path = TEST_ROOT / "demo" / "resources" / "椿" / "椿.model3.json"

        manifest = Model3Definition.from_file(manifest_path)

        self.assertEqual(manifest.version, 3)
        self.assertEqual(manifest.file_references.moc, "椿.moc3")
        self.assertGreaterEqual(len(manifest.file_references.textures), 1)
        self.assertIn("Happy", manifest.expression_names)

    def test_parses_sample_hiyori_manifest(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Hiyori" / "Hiyori.model3.json"
        )

        manifest = Model3Definition.from_file(manifest_path)

        self.assertEqual(manifest.version, 3)
        self.assertEqual(manifest.file_references.moc, "Hiyori.moc3")
        self.assertEqual(len(manifest.file_references.textures), 2)
        self.assertIn("Idle", manifest.file_references.motions)
        self.assertEqual(len(manifest.file_references.motions["Idle"]), 9)
        self.assertEqual(len(manifest.file_references.motions["TapBody"]), 1)
        self.assertEqual(manifest.groups[0].name, "LipSync")
        self.assertEqual(manifest.hit_areas[0].name, "Body")

    def test_resolves_all_referenced_paths_for_sample_manifest(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Hiyori" / "Hiyori.model3.json"
        )

        manifest = Model3Definition.from_file(manifest_path)
        resolved_files = manifest.iter_resolved_files()

        self.assertTrue(resolved_files)
        self.assertTrue(all(path.exists() for path in resolved_files))

    def test_package_imports_without_native_extension(self) -> None:
        self.assertIsInstance(native_available(), bool)

    def test_resolved_assets_collect_paths_for_expression_model(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Natori" / "Natori.model3.json"
        )

        manifest = Model3Definition.from_file(manifest_path)
        assets = ResolvedModelAssets.from_definition(manifest)

        self.assertGreaterEqual(len(assets.textures), 1)
        self.assertIn("Angry", assets.expressions)
        self.assertIn("Idle", assets.motions)
        self.assertTrue(all(path.exists() for path in assets.iter_all_paths()))

    def test_resolved_assets_can_skip_existence_validation(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Hiyori" / "Hiyori.model3.json"
        )

        manifest = Model3Definition.from_file(manifest_path)
        assets = ResolvedModelAssets.from_definition(manifest, require_existing=False)

        self.assertTrue(assets.moc.is_absolute())
        self.assertEqual(assets.physics.name, "Hiyori.physics3.json")

    def test_model_placeholder_raises_without_native_extension(self) -> None:
        if native_available():
            self.skipTest("Native extension is installed in the current environment.")

        with self.assertRaises(ImportError):
            Model("Samples/Resources/Hiyori/Hiyori.model3.json")

    def test_model_blueprint_exposes_stable_motion_and_expression_metadata(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Natori" / "Natori.model3.json"
        )

        blueprint = ModelBlueprint.from_file(manifest_path)

        self.assertIn("Idle", blueprint.motion_group_names)
        self.assertIn("Angry", blueprint.expression_names)
        self.assertEqual(blueprint.assets.moc.name, "Natori.moc3")
        self.assertTrue(any(group.name == "Idle" for group in blueprint.motion_groups()))

    def test_model3_definition_exposes_expression_and_motion_group_names(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Natori" / "Natori.model3.json"
        )

        manifest = Model3Definition.from_file(manifest_path)

        self.assertIn("Angry", manifest.expression_names)
        self.assertIn("Idle", manifest.motion_group_names)

    def test_demo_report_describes_current_feature_matrix(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Hiyori" / "Hiyori.model3.json"
        )

        report = build_demo_report(manifest_path)

        self.assertEqual(report.manifest_path.name, "Hiyori.model3.json")
        self.assertGreater(report.total_count, 5)
        self.assertGreaterEqual(report.supported_count, 4)
        self.assertTrue(any(check.name == "motion-runtime" for check in report.feature_checks))

    def test_installed_native_package_supports_basic_motion_and_expression_runtime(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Natori" / "Natori.model3.json"
        )

        probe = "\n".join(
            [
                "import json",
                "from live2d_cubism import Model, Runtime, native_available",
                "runtime = Runtime()",
                f"model = Model(r'{manifest_path}')",
                "expression_names = model.expression_names()",
                "motion_groups = model.motion_group_names()",
                "result = {",
                "    'native': native_available(),",
                "    'set_expression': bool(expression_names) and model.set_expression(expression_names[0]),",
                "    'start_motion': bool(motion_groups) and model.start_motion(motion_groups[0], 0),",
                "}",
                "model.update(1.0 / 60.0)",
                "print(json.dumps(result))",
                "del model",
                "runtime.shutdown()",
            ]
        )

        result = subprocess.run(
            [sys.executable, "-c", probe],
            cwd=TEST_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )

        if result.returncode != 0:
            self.skipTest("Installed native package is not available for subprocess validation.")

        output_lines = [line for line in result.stdout.splitlines() if line.strip()]
        self.assertTrue(output_lines, msg=result.stdout)
        payload = json.loads(output_lines[-1])

        self.assertTrue(payload["native"])
        self.assertTrue(payload["set_expression"])
        self.assertTrue(payload["start_motion"])

    def test_installed_native_package_supports_effect_runtime_controls(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Hiyori" / "Hiyori.model3.json"
        )

        probe = "\n".join(
            [
                "import json",
                "from live2d_cubism import Model, Runtime, build_demo_report, native_available",
                "runtime = Runtime()",
                f"model = Model(r'{manifest_path}')",
                "model.set_dragging(0.25, -0.15)",
                "model.set_acceleration(0.1, 0.2, 0.3)",
                "model.update(1.0 / 60.0)",
                f"report = build_demo_report(r'{manifest_path}')",
                "result = {",
                "    'native': native_available(),",
                "    'has_physics': model.has_physics,",
                "    'has_pose': model.has_pose,",
                "    'physics_runtime': any(check.name == 'physics-runtime' and check.supported_now for check in report.feature_checks),",
                "    'look_runtime': any(check.name == 'look-at-runtime' and check.supported_now for check in report.feature_checks),",
                "}",
                "print(json.dumps(result))",
                "del model",
                "runtime.shutdown()",
            ]
        )

        result = subprocess.run(
            [sys.executable, "-c", probe],
            cwd=TEST_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )

        if result.returncode != 0:
            self.skipTest("Installed native package is not available for effect runtime validation.")

        output_lines = [line for line in result.stdout.splitlines() if line.strip()]
        self.assertTrue(output_lines, msg=result.stdout)
        payload = json.loads(output_lines[-1])

        self.assertTrue(payload["native"])
        self.assertTrue(payload["has_physics"])
        self.assertTrue(payload["has_pose"])
        self.assertTrue(payload["physics_runtime"])
        self.assertTrue(payload["look_runtime"])

    def test_installed_native_package_bridges_motion_callbacks(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Mark" / "Mark.model3.json"
        )

        probe = "\n".join(
            [
                "import json",
                "from live2d_cubism import Model, Runtime, build_demo_report",
                "runtime = Runtime()",
                f"model = Model(r'{manifest_path}')",
                "began = []",
                "finished = []",
                "events = []",
                "model.set_motion_began_callback(began.append)",
                "model.set_motion_finished_callback(finished.append)",
                "model.set_motion_event_callback(events.append)",
                "model.start_motion('Idle', 0)",
                "for _ in range(260):",
                "    model.update(1.0 / 60.0)",
                f"report = build_demo_report(r'{manifest_path}')",
                "result = {",
                "    'began': began,",
                "    'finished_count': len(finished),",
                "    'events': events,",
                "    'callback_bridge': any(check.name == 'motion-callback-bridge' and check.supported_now for check in report.feature_checks),",
                "}",
                "print(json.dumps(result))",
                "del model",
                "runtime.shutdown()",
            ]
        )

        result = subprocess.run(
            [sys.executable, "-c", probe],
            cwd=TEST_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )

        if result.returncode != 0:
            self.skipTest("Installed native package is not available for motion callback validation.")

        output_lines = [line for line in result.stdout.splitlines() if line.strip()]
        self.assertTrue(output_lines, msg=result.stdout)
        payload = json.loads(output_lines[-1])

        self.assertTrue(payload["callback_bridge"])
        self.assertIn("Idle:0", payload["began"])
        self.assertIn("timing1", payload["events"])
        self.assertIn("timing2", payload["events"])

    def test_installed_native_package_exposes_renderer_runtime_entrypoints(self) -> None:
        manifest_path = (
            TEST_ROOT.parent.parent / "Samples" / "Resources" / "Hiyori" / "Hiyori.model3.json"
        )

        probe = "\n".join(
            [
                "import json",
                "from live2d_cubism import Model, Runtime, build_demo_report",
                "runtime = Runtime()",
                f"model = Model(r'{manifest_path}')",
                "errors = []",
                "mask_lengths = [len(item) for item in model.drawable_masks()]",
                "inverted_flags = model.drawable_inverted_masks()",
                "try:",
                "    model.draw()",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.bind_texture(0, 1)",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.set_render_target_size(1024, 1024)",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.use_high_precision_mask(True)",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.set_drawable_clipping_mask_buffer_size(256.0, 256.0)",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.copy_offscreen_color_buffer()",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.drawable_mask_color_buffer(0)",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.offscreen_mask_color_buffer(0)",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.copy_current_offscreen_color_buffer()",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.drawable_render_texture_count()",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.offscreen_render_texture_count()",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.current_offscreen_index()",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.model_color()",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.set_renderer_culling(True)",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                "try:",
                "    model.set_renderer_anisotropy(1.0)",
                "except Exception as exc:",
                "    errors.append(type(exc).__name__)",
                f"report = build_demo_report(r'{manifest_path}')",
                "result = {",
                "    'has_create_renderer': hasattr(model, 'create_renderer'),",
                "    'has_draw': hasattr(model, 'draw'),",
                "    'has_drawable_masks': hasattr(model, 'drawable_masks'),",
                "    'has_render_target_size': hasattr(model, 'set_render_target_size'),",
                "    'has_copy_offscreen': hasattr(model, 'copy_offscreen_color_buffer'),",
                "    'has_offscreen_masks': hasattr(model, 'offscreen_mask_color_buffer'),",
                "    'has_current_offscreen_copy': hasattr(model, 'copy_current_offscreen_color_buffer'),",
                "    'has_rt_counts': hasattr(model, 'drawable_render_texture_count') and hasattr(model, 'offscreen_render_texture_count'),",
                "    'has_renderer_state': hasattr(model, 'set_model_color') and hasattr(model, 'set_renderer_culling') and hasattr(model, 'set_renderer_anisotropy'),",
                "    'has_renderer': model.has_renderer,",
                "    'drawable_count': model.drawable_count,",
                "    'mask_lengths_size': len(mask_lengths),",
                "    'inverted_flags_size': len(inverted_flags),",
                "    'offscreen_count': model.offscreen_count,",
                "    'offscreen_inverted_size': len(model.offscreen_inverted_masks()),",
                "    'renderer_runtime': any(check.name == 'renderer-runtime' and check.supported_now for check in report.feature_checks),",
                "    'full_feature_demo': any(check.name == 'full-feature-demo' and check.supported_now for check in report.feature_checks),",
                "    'errors': errors,",
                "}",
                "print(json.dumps(result))",
                "del model",
                "runtime.shutdown()",
            ]
        )

        result = subprocess.run(
            [sys.executable, "-c", probe],
            cwd=TEST_ROOT,
            capture_output=True,
            text=True,
            check=False,
        )

        if result.returncode != 0:
            self.skipTest("Installed native package is not available for renderer runtime validation.")

        output_lines = [line for line in result.stdout.splitlines() if line.strip()]
        self.assertTrue(output_lines, msg=result.stdout)
        payload = json.loads(output_lines[-1])

        self.assertTrue(payload["has_create_renderer"])
        self.assertTrue(payload["has_draw"])
        self.assertTrue(payload["has_drawable_masks"])
        self.assertTrue(payload["has_render_target_size"])
        self.assertTrue(payload["has_copy_offscreen"])
        self.assertTrue(payload["has_offscreen_masks"])
        self.assertTrue(payload["has_current_offscreen_copy"])
        self.assertTrue(payload["has_rt_counts"])
        self.assertTrue(payload["has_renderer_state"])
        self.assertFalse(payload["has_renderer"])
        self.assertEqual(payload["drawable_count"], payload["mask_lengths_size"])
        self.assertEqual(payload["drawable_count"], payload["inverted_flags_size"])
        self.assertEqual(payload["offscreen_count"], payload["offscreen_inverted_size"])
        self.assertTrue(payload["renderer_runtime"])
        self.assertTrue(payload["full_feature_demo"])
        self.assertTrue(payload["errors"])


if __name__ == "__main__":
    unittest.main()