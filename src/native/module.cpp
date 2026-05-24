#include "model.hpp"
#include "runtime.hpp"

#include <pybind11/functional.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

namespace py = pybind11;

PYBIND11_MODULE(_live2d_cubism_native, module)
{
    module.doc() = "Native bindings for the Live2D Cubism OpenGL runtime scaffold.";

    py::enum_<live2d::python::LogLevel>(module, "LogLevel")
        .value("VERBOSE", live2d::python::LogLevel::Verbose)
        .value("DEBUG", live2d::python::LogLevel::Debug)
        .value("INFO", live2d::python::LogLevel::Info)
        .value("WARNING", live2d::python::LogLevel::Warning)
        .value("ERROR", live2d::python::LogLevel::Error)
        .value("OFF", live2d::python::LogLevel::Off)
        .export_values();

    py::class_<live2d::python::CubismRuntime, std::shared_ptr<live2d::python::CubismRuntime>>(module, "Runtime")
        .def(py::init<live2d::python::LogLevel>(), py::arg("log_level") = live2d::python::LogLevel::Warning)
        .def_property_readonly("started", &live2d::python::CubismRuntime::is_started)
        .def_property_readonly("initialized", &live2d::python::CubismRuntime::is_initialized)
        .def_property_readonly("active", &live2d::python::CubismRuntime::is_active)
        .def_property_readonly("has_file_loader", &live2d::python::CubismRuntime::has_file_loader)
        .def_property_readonly("backend", &live2d::python::CubismRuntime::backend)
        .def("shutdown", &live2d::python::CubismRuntime::shutdown);

    py::class_<live2d::python::CubismModelHandle, std::shared_ptr<live2d::python::CubismModelHandle>>(module, "Model")
        .def(py::init<const std::string&>(), py::arg("model3_path"))
        .def_property_readonly("manifest_path", &live2d::python::CubismModelHandle::manifest_path)
        .def_property_readonly("model_home_dir", &live2d::python::CubismModelHandle::model_home_dir)
        .def_property_readonly("parameter_count", &live2d::python::CubismModelHandle::parameter_count)
        .def_property_readonly("part_count", &live2d::python::CubismModelHandle::part_count)
        .def_property_readonly("drawable_count", &live2d::python::CubismModelHandle::drawable_count)
        .def_property_readonly("canvas_width", &live2d::python::CubismModelHandle::canvas_width)
        .def_property_readonly("canvas_height", &live2d::python::CubismModelHandle::canvas_height)
        .def_property_readonly("pixels_per_unit", &live2d::python::CubismModelHandle::pixels_per_unit)
        .def_property_readonly("offscreen_count", &live2d::python::CubismModelHandle::offscreen_count)
        .def_property_readonly("has_physics", &live2d::python::CubismModelHandle::has_physics)
        .def_property_readonly("has_pose", &live2d::python::CubismModelHandle::has_pose)
        .def_property_readonly("has_user_data", &live2d::python::CubismModelHandle::has_user_data)
        .def_property_readonly("expression_count", &live2d::python::CubismModelHandle::expression_count)
        .def_property_readonly("motions_finished", &live2d::python::CubismModelHandle::motions_finished)
        .def_property_readonly("expressions_finished", &live2d::python::CubismModelHandle::expressions_finished)
        .def("expression_names", &live2d::python::CubismModelHandle::expression_names)
        .def("motion_group_names", &live2d::python::CubismModelHandle::motion_group_names)
        .def("motion_files", &live2d::python::CubismModelHandle::motion_files)
        .def("set_expression", &live2d::python::CubismModelHandle::set_expression, py::arg("expression_name"))
        .def("start_motion", &live2d::python::CubismModelHandle::start_motion, py::arg("group"), py::arg("motion_index"), py::arg("priority") = 3)
        .def("stop_all_motions", &live2d::python::CubismModelHandle::stop_all_motions)
        .def("set_dragging", &live2d::python::CubismModelHandle::set_dragging, py::arg("x"), py::arg("y"))
        .def("set_acceleration", &live2d::python::CubismModelHandle::set_acceleration, py::arg("x"), py::arg("y"), py::arg("z"))
        .def_property_readonly("has_renderer", &live2d::python::CubismModelHandle::has_renderer)
        .def("create_renderer", &live2d::python::CubismModelHandle::create_renderer, py::arg("width"), py::arg("height"), py::arg("mask_buffer_count") = 1)
        .def("delete_renderer", &live2d::python::CubismModelHandle::delete_renderer)
        .def("set_renderer_premultiplied_alpha", &live2d::python::CubismModelHandle::set_renderer_premultiplied_alpha, py::arg("enabled"))
        .def("bind_texture", &live2d::python::CubismModelHandle::bind_texture, py::arg("model_texture_index"), py::arg("gl_texture_id"))
        .def("bind_textures_from_model", &live2d::python::CubismModelHandle::bind_textures_from_model)
        .def("set_mvp_matrix", &live2d::python::CubismModelHandle::set_mvp_matrix, py::arg("matrix_4x4"))
        .def("set_standard_viewport_mvp", &live2d::python::CubismModelHandle::set_standard_viewport_mvp, py::arg("width"), py::arg("height"), py::arg("scale") = 1.0f)
        .def("draw", &live2d::python::CubismModelHandle::draw)
        .def("set_motion_event_callback", [](live2d::python::CubismModelHandle& self, py::object callback)
        {
            if (callback.is_none())
            {
                self.set_motion_event_callback({});
                return;
            }

            py::function function = callback.cast<py::function>();
            self.set_motion_event_callback([function](const std::string& event_value)
            {
                py::gil_scoped_acquire acquire;
                function(event_value);
            });
        }, py::arg("callback"))
        .def("set_motion_began_callback", [](live2d::python::CubismModelHandle& self, py::object callback)
        {
            if (callback.is_none())
            {
                self.set_motion_began_callback({});
                return;
            }

            py::function function = callback.cast<py::function>();
            self.set_motion_began_callback([function](const std::string& motion_name)
            {
                py::gil_scoped_acquire acquire;
                function(motion_name);
            });
        }, py::arg("callback"))
        .def("set_motion_finished_callback", [](live2d::python::CubismModelHandle& self, py::object callback)
        {
            if (callback.is_none())
            {
                self.set_motion_finished_callback({});
                return;
            }

            py::function function = callback.cast<py::function>();
            self.set_motion_finished_callback([function](const std::string& motion_name)
            {
                py::gil_scoped_acquire acquire;
                function(motion_name);
            });
        }, py::arg("callback"))
        .def("parameter_ids", &live2d::python::CubismModelHandle::parameter_ids)
        .def("parameter_value", &live2d::python::CubismModelHandle::parameter_value, py::arg("parameter_index"))
        .def("set_parameter_value", &live2d::python::CubismModelHandle::set_parameter_value, py::arg("parameter_index"), py::arg("value"), py::arg("weight") = 1.0f)
        .def("part_ids", &live2d::python::CubismModelHandle::part_ids)
        .def("part_opacity", &live2d::python::CubismModelHandle::part_opacity, py::arg("part_index"))
        .def("set_part_opacity", &live2d::python::CubismModelHandle::set_part_opacity, py::arg("part_index"), py::arg("opacity"))
        .def("drawable_ids", &live2d::python::CubismModelHandle::drawable_ids)
        .def("drawable_masks", &live2d::python::CubismModelHandle::drawable_masks)
        .def("drawable_inverted_masks", &live2d::python::CubismModelHandle::drawable_inverted_masks)
        .def("offscreen_inverted_masks", &live2d::python::CubismModelHandle::offscreen_inverted_masks)
        .def("set_render_target_size", &live2d::python::CubismModelHandle::set_render_target_size, py::arg("width"), py::arg("height"))
        .def("use_high_precision_mask", &live2d::python::CubismModelHandle::use_high_precision_mask, py::arg("enabled"))
        .def("is_using_high_precision_mask", &live2d::python::CubismModelHandle::is_using_high_precision_mask)
        .def("set_drawable_clipping_mask_buffer_size", &live2d::python::CubismModelHandle::set_drawable_clipping_mask_buffer_size, py::arg("width"), py::arg("height"))
        .def("drawable_clipping_mask_buffer_size", &live2d::python::CubismModelHandle::drawable_clipping_mask_buffer_size)
        .def("set_offscreen_clipping_mask_buffer_size", &live2d::python::CubismModelHandle::set_offscreen_clipping_mask_buffer_size, py::arg("width"), py::arg("height"))
        .def("offscreen_clipping_mask_buffer_size", &live2d::python::CubismModelHandle::offscreen_clipping_mask_buffer_size)
        .def("drawable_render_texture_count", &live2d::python::CubismModelHandle::drawable_render_texture_count)
        .def("offscreen_render_texture_count", &live2d::python::CubismModelHandle::offscreen_render_texture_count)
        .def("has_current_offscreen", &live2d::python::CubismModelHandle::has_current_offscreen)
        .def("current_offscreen_index", &live2d::python::CubismModelHandle::current_offscreen_index)
        .def("copy_offscreen_color_buffer", &live2d::python::CubismModelHandle::copy_offscreen_color_buffer)
        .def("copy_current_offscreen_color_buffer", &live2d::python::CubismModelHandle::copy_current_offscreen_color_buffer)
        .def("drawable_mask_color_buffer", &live2d::python::CubismModelHandle::drawable_mask_color_buffer, py::arg("index"))
        .def("offscreen_mask_color_buffer", &live2d::python::CubismModelHandle::offscreen_mask_color_buffer, py::arg("index"))
        .def("set_model_color", &live2d::python::CubismModelHandle::set_model_color, py::arg("r"), py::arg("g"), py::arg("b"), py::arg("a"))
        .def("model_color", &live2d::python::CubismModelHandle::model_color)
        .def("set_renderer_culling", &live2d::python::CubismModelHandle::set_renderer_culling, py::arg("enabled"))
        .def("renderer_culling", &live2d::python::CubismModelHandle::renderer_culling)
        .def("set_renderer_anisotropy", &live2d::python::CubismModelHandle::set_renderer_anisotropy, py::arg("value"))
        .def("renderer_anisotropy", &live2d::python::CubismModelHandle::renderer_anisotropy)
        .def("update", &live2d::python::CubismModelHandle::update, py::arg("delta_time_seconds") = 0.0f);
}
