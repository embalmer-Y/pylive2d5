#pragma once

#include <CubismModelSettingJson.hpp>
#include <Model/CubismUserModel.hpp>
#include <Type/csmVector.hpp>

#include <functional>
#include <filesystem>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace live2d::python
{

class CubismModelHandle final : public Csm::CubismUserModel
{
public:
    explicit CubismModelHandle(const std::string& model3_path);
    ~CubismModelHandle() override;

    CubismModelHandle(const CubismModelHandle&) = delete;
    CubismModelHandle& operator=(const CubismModelHandle&) = delete;

    std::string manifest_path() const;
    std::string model_home_dir() const;

    int parameter_count() const;
    std::vector<std::string> parameter_ids() const;
    float parameter_value(int parameter_index) const;
    void set_parameter_value(int parameter_index, float value, float weight = 1.0f);

    int part_count() const;
    std::vector<std::string> part_ids() const;
    float part_opacity(int part_index) const;
    void set_part_opacity(int part_index, float opacity);

    int drawable_count() const;
    std::vector<std::string> drawable_ids() const;
    std::vector<std::vector<int>> drawable_masks() const;
    std::vector<bool> drawable_inverted_masks() const;
    int offscreen_count() const;
    std::vector<bool> offscreen_inverted_masks() const;

    float canvas_width() const;
    float canvas_height() const;
    float pixels_per_unit() const;

    bool has_physics() const;
    bool has_pose() const;
    bool has_user_data() const;
    int expression_count() const;
    std::vector<std::string> expression_names() const;
    std::vector<std::string> motion_group_names() const;
    std::map<std::string, std::vector<std::string>> motion_files() const;
    bool set_expression(const std::string& expression_name);
    bool start_motion(const std::string& group, int motion_index, int priority = 3);
    void stop_all_motions();
    bool motions_finished() const;
    bool expressions_finished() const;
    void set_dragging(float x, float y);
    void set_acceleration(float x, float y, float z);
    bool has_renderer();
    void create_renderer(unsigned int width, unsigned int height, int mask_buffer_count = 1);
    void delete_renderer();
    void set_renderer_premultiplied_alpha(bool enabled);
    void set_render_target_size(unsigned int width, unsigned int height);
    void use_high_precision_mask(bool enabled);
    bool is_using_high_precision_mask();
    void set_drawable_clipping_mask_buffer_size(float width, float height);
    std::vector<float> drawable_clipping_mask_buffer_size();
    void set_offscreen_clipping_mask_buffer_size(float width, float height);
    std::vector<float> offscreen_clipping_mask_buffer_size();
    int drawable_render_texture_count();
    int offscreen_render_texture_count();
    bool has_current_offscreen();
    int current_offscreen_index();
    unsigned int copy_offscreen_color_buffer();
    unsigned int copy_current_offscreen_color_buffer();
    unsigned int drawable_mask_color_buffer(int index);
    unsigned int offscreen_mask_color_buffer(int index);
    void set_model_color(float r, float g, float b, float a);
    std::vector<float> model_color();
    void set_renderer_culling(bool enabled);
    bool renderer_culling();
    void set_renderer_anisotropy(float value);
    float renderer_anisotropy();
    void bind_texture(unsigned int model_texture_index, unsigned int gl_texture_id);
    void bind_textures_from_model();
    void set_mvp_matrix(const std::vector<float>& matrix_4x4);
    void set_standard_viewport_mvp(unsigned int width, unsigned int height, float scale = 1.0f);
    void draw();
    void set_motion_event_callback(std::function<void(const std::string&)> callback);
    void set_motion_began_callback(std::function<void(const std::string&)> callback);
    void set_motion_finished_callback(std::function<void(const std::string&)> callback);

    void update(float delta_time_seconds = 0.0f);

private:
    static std::vector<Csm::csmByte> ReadBinaryFile(const std::filesystem::path& path);
    static std::string MotionKey(const std::string& group, int motion_index);
    static void OnMotionBegan(Csm::ACubismMotion* motion);
    static void OnMotionFinished(Csm::ACubismMotion* motion);
    void ConfigureUpdaters();
    void DispatchMotionBegan(Csm::ACubismMotion* motion);
    void DispatchMotionFinished(Csm::ACubismMotion* motion);
    void LoadFromManifest(const std::filesystem::path& model3_path);
    std::string IdToString(Csm::CubismIdHandle handle) const;
    std::string MotionNameFor(const Csm::ACubismMotion* motion) const;
    void MotionEventFired(const Csm::csmString& eventValue) override;

    std::filesystem::path _manifest_path;
    std::filesystem::path _model_home_dir;
    Csm::CubismModelSettingJson* _model_setting;
    std::unordered_map<std::string, Csm::ACubismMotion*> _motions;
    std::unordered_map<const Csm::ACubismMotion*, std::string> _motion_names;
    std::unordered_map<std::string, Csm::ACubismMotion*> _expressions;
    std::vector<unsigned int> _owned_texture_ids;
    Csm::csmVector<Csm::CubismIdHandle> _eye_blink_ids;
    Csm::csmVector<Csm::CubismIdHandle> _lip_sync_ids;
    Csm::csmBool _motion_updated;
    std::function<void(const std::string&)> _motion_event_callback;
    std::function<void(const std::string&)> _motion_began_callback;
    std::function<void(const std::string&)> _motion_finished_callback;
};

} // namespace live2d::python
