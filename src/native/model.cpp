#include "model.hpp"

#include <CubismDefaultParameterId.hpp>
#include <Effect/CubismBreath.hpp>
#include <Effect/CubismEyeBlink.hpp>
#include <Effect/CubismLook.hpp>
#include <Id/CubismId.hpp>
#include <Id/CubismIdManager.hpp>
#include <Motion/CubismMotion.hpp>
#include <Motion/CubismBreathUpdater.hpp>
#include <Motion/CubismExpressionUpdater.hpp>
#include <Motion/CubismEyeBlinkUpdater.hpp>
#include <Motion/CubismLookUpdater.hpp>
#include <Motion/CubismPhysicsUpdater.hpp>
#include <Motion/CubismPoseUpdater.hpp>
#include <Rendering/OpenGL/CubismRenderer_OpenGLES2.hpp>
#include <Math/CubismMatrix44.hpp>

#include <fstream>
#include <algorithm>
#include <stdexcept>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_ONLY_PNG
#include <stb_image.h>

#ifdef _WIN32
#include <Windows.h>
#endif

namespace live2d::python
{

namespace
{

std::filesystem::path ResolveAssetPath(const std::filesystem::path& root, const char* relative_path)
{
    if (relative_path == nullptr || relative_path[0] == '\0')
    {
        return {};
    }

    return (root / std::filesystem::u8path(relative_path)).lexically_normal();
}

void EnsureModelLoaded(Csm::CubismModel* model)
{
    if (model == nullptr)
    {
        throw std::runtime_error("Cubism model is not loaded.");
    }
}

void DeleteOwnedTextures(std::vector<unsigned int>& texture_ids)
{
    if (texture_ids.empty())
    {
        return;
    }

    std::vector<GLuint> gl_texture_ids(texture_ids.begin(), texture_ids.end());
    glDeleteTextures(static_cast<GLsizei>(gl_texture_ids.size()), gl_texture_ids.data());
    texture_ids.clear();
}

} // namespace

CubismModelHandle::CubismModelHandle(const std::string& model3_path)
    : _model_setting(nullptr)
    , _motion_updated(false)
{
    if (!Csm::CubismFramework::IsInitialized())
    {
        throw std::runtime_error("Cubism runtime is not initialized. Construct Runtime() before Model().");
    }

    LoadFromManifest(std::filesystem::u8path(model3_path));
}

CubismModelHandle::~CubismModelHandle()
{
    DeleteOwnedTextures(_owned_texture_ids);

    for (auto& entry : _motions)
    {
        Csm::ACubismMotion::Delete(entry.second);
    }

    _motions.clear();

    for (auto& entry : _expressions)
    {
        Csm::ACubismMotion::Delete(entry.second);
    }

    _expressions.clear();

    delete _model_setting;
    _model_setting = nullptr;
}

std::string CubismModelHandle::manifest_path() const
{
    return _manifest_path.string();
}

std::string CubismModelHandle::model_home_dir() const
{
    return _model_home_dir.string();
}

int CubismModelHandle::parameter_count() const
{
    EnsureModelLoaded(GetModel());
    return GetModel()->GetParameterCount();
}

std::vector<std::string> CubismModelHandle::parameter_ids() const
{
    EnsureModelLoaded(GetModel());

    std::vector<std::string> ids;
    ids.reserve(static_cast<std::size_t>(GetModel()->GetParameterCount()));

    for (Csm::csmInt32 index = 0; index < GetModel()->GetParameterCount(); ++index)
    {
        ids.push_back(IdToString(GetModel()->GetParameterId(index)));
    }

    return ids;
}

float CubismModelHandle::parameter_value(int parameter_index) const
{
    EnsureModelLoaded(GetModel());
    return GetModel()->GetParameterValue(parameter_index);
}

void CubismModelHandle::set_parameter_value(int parameter_index, float value, float weight)
{
    EnsureModelLoaded(GetModel());
    GetModel()->SetParameterValue(parameter_index, value, weight);
}

int CubismModelHandle::part_count() const
{
    EnsureModelLoaded(GetModel());
    return GetModel()->GetPartCount();
}

std::vector<std::string> CubismModelHandle::part_ids() const
{
    EnsureModelLoaded(GetModel());

    std::vector<std::string> ids;
    ids.reserve(static_cast<std::size_t>(GetModel()->GetPartCount()));

    for (Csm::csmInt32 index = 0; index < GetModel()->GetPartCount(); ++index)
    {
        ids.push_back(IdToString(GetModel()->GetPartId(index)));
    }

    return ids;
}

float CubismModelHandle::part_opacity(int part_index) const
{
    EnsureModelLoaded(GetModel());
    return GetModel()->GetPartOpacity(part_index);
}

void CubismModelHandle::set_part_opacity(int part_index, float opacity)
{
    EnsureModelLoaded(GetModel());
    GetModel()->SetPartOpacity(part_index, opacity);
}

int CubismModelHandle::drawable_count() const
{
    EnsureModelLoaded(GetModel());
    return GetModel()->GetDrawableCount();
}

std::vector<std::string> CubismModelHandle::drawable_ids() const
{
    EnsureModelLoaded(GetModel());

    std::vector<std::string> ids;
    ids.reserve(static_cast<std::size_t>(GetModel()->GetDrawableCount()));

    for (Csm::csmInt32 index = 0; index < GetModel()->GetDrawableCount(); ++index)
    {
        ids.push_back(IdToString(GetModel()->GetDrawableId(index)));
    }

    return ids;
}

std::vector<std::vector<int>> CubismModelHandle::drawable_masks() const
{
    EnsureModelLoaded(GetModel());

    const Csm::csmInt32 drawable_count = GetModel()->GetDrawableCount();
    const Csm::csmInt32** masks = GetModel()->GetDrawableMasks();
    const Csm::csmInt32* mask_counts = GetModel()->GetDrawableMaskCounts();

    std::vector<std::vector<int>> result;
    result.reserve(static_cast<std::size_t>(drawable_count));

    for (Csm::csmInt32 drawable_index = 0; drawable_index < drawable_count; ++drawable_index)
    {
        std::vector<int> drawable_mask_indices;
        const Csm::csmInt32 count = mask_counts == nullptr ? 0 : mask_counts[drawable_index];

        if (count > 0 && masks != nullptr && masks[drawable_index] != nullptr)
        {
            drawable_mask_indices.reserve(static_cast<std::size_t>(count));
            for (Csm::csmInt32 mask_index = 0; mask_index < count; ++mask_index)
            {
                drawable_mask_indices.push_back(static_cast<int>(masks[drawable_index][mask_index]));
            }
        }

        result.push_back(std::move(drawable_mask_indices));
    }

    return result;
}

std::vector<bool> CubismModelHandle::drawable_inverted_masks() const
{
    EnsureModelLoaded(GetModel());

    const Csm::csmInt32 drawable_count = GetModel()->GetDrawableCount();
    std::vector<bool> result;
    result.reserve(static_cast<std::size_t>(drawable_count));

    for (Csm::csmInt32 drawable_index = 0; drawable_index < drawable_count; ++drawable_index)
    {
        result.push_back(static_cast<bool>(GetModel()->GetDrawableInvertedMask(drawable_index)));
    }

    return result;
}

int CubismModelHandle::offscreen_count() const
{
    EnsureModelLoaded(GetModel());
    return GetModel()->GetOffscreenCount();
}

std::vector<bool> CubismModelHandle::offscreen_inverted_masks() const
{
    EnsureModelLoaded(GetModel());

    const Csm::csmInt32 count = GetModel()->GetOffscreenCount();
    std::vector<bool> result;
    result.reserve(static_cast<std::size_t>(count));

    for (Csm::csmInt32 index = 0; index < count; ++index)
    {
        result.push_back(static_cast<bool>(GetModel()->GetOffscreenInvertedMask(index)));
    }

    return result;
}

float CubismModelHandle::canvas_width() const
{
    EnsureModelLoaded(GetModel());
    return GetModel()->GetCanvasWidth();
}

float CubismModelHandle::canvas_height() const
{
    EnsureModelLoaded(GetModel());
    return GetModel()->GetCanvasHeight();
}

float CubismModelHandle::pixels_per_unit() const
{
    EnsureModelLoaded(GetModel());
    return GetModel()->GetPixelsPerUnit();
}

bool CubismModelHandle::has_physics() const
{
    return _physics != nullptr;
}

bool CubismModelHandle::has_pose() const
{
    return _pose != nullptr;
}

bool CubismModelHandle::has_user_data() const
{
    return _modelUserData != nullptr;
}

int CubismModelHandle::expression_count() const
{
    return static_cast<int>(_expressions.size());
}

std::vector<std::string> CubismModelHandle::expression_names() const
{
    std::vector<std::string> names;
    names.reserve(_expressions.size());

    for (const auto& entry : _expressions)
    {
        names.push_back(entry.first);
    }

    std::sort(names.begin(), names.end());

    return names;
}

std::vector<std::string> CubismModelHandle::motion_group_names() const
{
    if (_model_setting == nullptr)
    {
        return {};
    }

    std::vector<std::string> names;
    names.reserve(static_cast<std::size_t>(_model_setting->GetMotionGroupCount()));

    for (Csm::csmInt32 index = 0; index < _model_setting->GetMotionGroupCount(); ++index)
    {
        names.emplace_back(_model_setting->GetMotionGroupName(index));
    }

    return names;
}

std::map<std::string, std::vector<std::string>> CubismModelHandle::motion_files() const
{
    std::map<std::string, std::vector<std::string>> motions;

    if (_model_setting == nullptr)
    {
        return motions;
    }

    for (Csm::csmInt32 group_index = 0; group_index < _model_setting->GetMotionGroupCount(); ++group_index)
    {
        const std::string group_name = _model_setting->GetMotionGroupName(group_index);
        const Csm::csmInt32 motion_count = _model_setting->GetMotionCount(group_name.c_str());
        auto& group_motions = motions[group_name];
        group_motions.reserve(static_cast<std::size_t>(motion_count));

        for (Csm::csmInt32 motion_index = 0; motion_index < motion_count; ++motion_index)
        {
            group_motions.emplace_back(_model_setting->GetMotionFileName(group_name.c_str(), motion_index));
        }
    }

    return motions;
}

bool CubismModelHandle::set_expression(const std::string& expression_name)
{
    const auto expression = _expressions.find(expression_name);
    if (expression == _expressions.end() || expression->second == nullptr)
    {
        return false;
    }

    return _expressionManager->StartMotion(expression->second, false) != Csm::InvalidMotionQueueEntryHandleValue;
}

bool CubismModelHandle::start_motion(const std::string& group, int motion_index, int priority)
{
    if (_model_setting == nullptr)
    {
        throw std::runtime_error("Model settings are not loaded.");
    }

    if (motion_index < 0)
    {
        throw std::out_of_range("Motion index must be non-negative.");
    }

    const Csm::csmInt32 motion_count = _model_setting->GetMotionCount(group.c_str());
    if (motion_index >= motion_count)
    {
        throw std::out_of_range("Motion index is out of range for group: " + group);
    }

    if (priority < 1)
    {
        throw std::out_of_range("Motion priority must be at least 1.");
    }

    const auto motion = _motions.find(MotionKey(group, motion_index));
    if (motion == _motions.end() || motion->second == nullptr)
    {
        return false;
    }

    motion->second->SetBeganMotionHandlerAndMotionCustomData(&CubismModelHandle::OnMotionBegan, this);
    motion->second->SetFinishedMotionHandlerAndMotionCustomData(&CubismModelHandle::OnMotionFinished, this);

    if (priority >= 3)
    {
        _motionManager->SetReservePriority(priority);
    }
    else if (!_motionManager->ReserveMotion(priority))
    {
        return false;
    }

    return _motionManager->StartMotionPriority(motion->second, false, priority) != Csm::InvalidMotionQueueEntryHandleValue;
}

void CubismModelHandle::stop_all_motions()
{
    _motionManager->StopAllMotions();
    _expressionManager->StopAllMotions();
}

bool CubismModelHandle::motions_finished() const
{
    return _motionManager->IsFinished();
}

bool CubismModelHandle::expressions_finished() const
{
    return _expressionManager->IsFinished();
}

void CubismModelHandle::set_dragging(float x, float y)
{
    SetDragging(x, y);
}

void CubismModelHandle::set_acceleration(float x, float y, float z)
{
    SetAcceleration(x, y, z);
}

bool CubismModelHandle::has_renderer()
{
    return GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>() != nullptr;
}

void CubismModelHandle::create_renderer(unsigned int width, unsigned int height, int mask_buffer_count)
{
    EnsureModelLoaded(GetModel());

    if (mask_buffer_count < 0)
    {
        throw std::out_of_range("mask_buffer_count must be non-negative.");
    }

#ifdef _WIN32
    __try
    {
        CreateRenderer(static_cast<Csm::csmUint32>(width), static_cast<Csm::csmUint32>(height), mask_buffer_count);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        throw std::runtime_error("Native access violation during create_renderer(). Try compatibility options or a different model.");
    }
#else
    CreateRenderer(static_cast<Csm::csmUint32>(width), static_cast<Csm::csmUint32>(height), mask_buffer_count);
#endif
}

void CubismModelHandle::delete_renderer()
{
    DeleteOwnedTextures(_owned_texture_ids);
    DeleteRenderer();
}

void CubismModelHandle::set_renderer_premultiplied_alpha(bool enabled)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    renderer->IsPremultipliedAlpha(enabled);
}

void CubismModelHandle::set_render_target_size(unsigned int width, unsigned int height)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    SetRenderTargetSize(static_cast<Csm::csmUint32>(width), static_cast<Csm::csmUint32>(height));
}

void CubismModelHandle::use_high_precision_mask(bool enabled)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    renderer->UseHighPrecisionMask(enabled);
}

bool CubismModelHandle::is_using_high_precision_mask()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    return renderer->IsUsingHighPrecisionMask();
}

void CubismModelHandle::set_drawable_clipping_mask_buffer_size(float width, float height)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    if (width <= 0.0f || height <= 0.0f)
    {
        throw std::out_of_range("width and height must be positive.");
    }

    renderer->SetDrawableClippingMaskBufferSize(width, height);
}

std::vector<float> CubismModelHandle::drawable_clipping_mask_buffer_size()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    const auto size = renderer->GetDrawableClippingMaskBufferSize();
    return {size.X, size.Y};
}

void CubismModelHandle::set_offscreen_clipping_mask_buffer_size(float width, float height)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    if (width <= 0.0f || height <= 0.0f)
    {
        throw std::out_of_range("width and height must be positive.");
    }

    renderer->SetOffscreenClippingMaskBufferSize(width, height);
}

std::vector<float> CubismModelHandle::offscreen_clipping_mask_buffer_size()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    const auto size = renderer->GetOffscreenClippingMaskBufferSize();
    return {size.X, size.Y};
}

int CubismModelHandle::drawable_render_texture_count()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    return renderer->GetDrawableRenderTextureCount();
}

int CubismModelHandle::offscreen_render_texture_count()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    return renderer->GetOffscreenRenderTextureCount();
}

bool CubismModelHandle::has_current_offscreen()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    return renderer->GetCurrentOffscreen() != nullptr;
}

int CubismModelHandle::current_offscreen_index()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    auto* current = renderer->GetCurrentOffscreen();
    return current == nullptr ? -1 : current->GetOffscreenIndex();
}

unsigned int CubismModelHandle::copy_offscreen_color_buffer()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    const auto* target = renderer->CopyOffscreenRenderTarget();
    if (target == nullptr)
    {
        throw std::runtime_error("Failed to copy offscreen render target.");
    }

    return static_cast<unsigned int>(target->GetColorBuffer());
}

unsigned int CubismModelHandle::copy_current_offscreen_color_buffer()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    auto* current = renderer->GetCurrentOffscreen();
    if (current == nullptr || current->GetRenderTarget() == nullptr)
    {
        throw std::runtime_error("Current offscreen is not available.");
    }

    const auto* target = renderer->CopyRenderTarget(*current->GetRenderTarget());
    if (target == nullptr)
    {
        throw std::runtime_error("Failed to copy current offscreen render target.");
    }

    return static_cast<unsigned int>(target->GetColorBuffer());
}

unsigned int CubismModelHandle::drawable_mask_color_buffer(int index)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    const int count = renderer->GetDrawableRenderTextureCount();
    if (index < 0 || index >= count)
    {
        throw std::out_of_range("drawable mask buffer index is out of range.");
    }

    auto* buffer = renderer->GetDrawableMaskBuffer(index);
    if (buffer == nullptr)
    {
        throw std::runtime_error("Drawable mask buffer is unavailable.");
    }

    return static_cast<unsigned int>(buffer->GetColorBuffer());
}

unsigned int CubismModelHandle::offscreen_mask_color_buffer(int index)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    const int count = renderer->GetOffscreenRenderTextureCount();
    if (index < 0 || index >= count)
    {
        throw std::out_of_range("offscreen mask buffer index is out of range.");
    }

    auto* buffer = renderer->GetOffscreenMaskBuffer(index);
    if (buffer == nullptr)
    {
        throw std::runtime_error("Offscreen mask buffer is unavailable.");
    }

    return static_cast<unsigned int>(buffer->GetColorBuffer());
}

void CubismModelHandle::set_model_color(float r, float g, float b, float a)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    renderer->SetModelColor(r, g, b, a);
}

std::vector<float> CubismModelHandle::model_color()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    const auto color = renderer->GetModelColor();
    return {color.R, color.G, color.B, color.A};
}

void CubismModelHandle::set_renderer_culling(bool enabled)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    renderer->IsCulling(enabled);
}

bool CubismModelHandle::renderer_culling()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    return renderer->IsCulling();
}

void CubismModelHandle::set_renderer_anisotropy(float value)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    if (value < 0.0f)
    {
        throw std::out_of_range("anisotropy must be non-negative.");
    }

    renderer->SetAnisotropy(value);
}

float CubismModelHandle::renderer_anisotropy()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    return renderer->GetAnisotropy();
}

void CubismModelHandle::bind_texture(unsigned int model_texture_index, unsigned int gl_texture_id)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    renderer->BindTexture(static_cast<Csm::csmUint32>(model_texture_index), static_cast<GLuint>(gl_texture_id));
}

void CubismModelHandle::bind_textures_from_model()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    DeleteOwnedTextures(_owned_texture_ids);
    _owned_texture_ids.reserve(static_cast<std::size_t>(_model_setting->GetTextureCount()));

    for (Csm::csmInt32 texture_index = 0; texture_index < _model_setting->GetTextureCount(); ++texture_index)
    {
        const std::filesystem::path texture_path = ResolveAssetPath(_model_home_dir, _model_setting->GetTextureFileName(texture_index));
        if (texture_path.empty())
        {
            continue;
        }

        int width = 0;
        int height = 0;
        int channels = 0;

        const std::vector<Csm::csmByte> texture_bytes = ReadBinaryFile(texture_path);
        unsigned char* png = stbi_load_from_memory(
            texture_bytes.data(),
            static_cast<int>(texture_bytes.size()),
            &width,
            &height,
            &channels,
            STBI_rgb_alpha
        );

        if (png == nullptr)
        {
            throw std::runtime_error("Failed to decode texture file: " + texture_path.string());
        }

        GLuint texture_id = 0;
        glGenTextures(1, &texture_id);
        glBindTexture(GL_TEXTURE_2D, texture_id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, png);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
        stbi_image_free(png);

        _owned_texture_ids.push_back(static_cast<unsigned int>(texture_id));
        renderer->BindTexture(static_cast<Csm::csmUint32>(texture_index), texture_id);
    }
}

void CubismModelHandle::set_mvp_matrix(const std::vector<float>& matrix_4x4)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    if (matrix_4x4.size() != 16)
    {
        throw std::out_of_range("matrix_4x4 must contain exactly 16 float values.");
    }

    Csm::CubismMatrix44 matrix;
    float values[16];
    for (std::size_t index = 0; index < matrix_4x4.size(); ++index)
    {
        values[index] = matrix_4x4[index];
    }

    matrix.SetMatrix(values);
    renderer->SetMvpMatrix(&matrix);
}

void CubismModelHandle::set_standard_viewport_mvp(unsigned int width, unsigned int height, float scale)
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    if (width == 0 || height == 0)
    {
        throw std::out_of_range("width and height must be positive.");
    }

    if (scale <= 0.0f)
    {
        throw std::out_of_range("scale must be positive.");
    }

    Csm::CubismMatrix44 projection;
    projection.LoadIdentity();

    if (GetModel()->GetCanvasWidth() > 1.0f && width < height)
    {
        GetModelMatrix()->SetWidth(2.0f * scale);
        projection.Scale(1.0f, static_cast<float>(width) / static_cast<float>(height));
    }
    else
    {
        // Reset the base scale for non-portrait layouts before applying projection scaling.
        GetModelMatrix()->SetHeight(2.0f * scale);
        projection.Scale(static_cast<float>(height) / static_cast<float>(width), 1.0f);
    }

    projection.MultiplyByMatrix(GetModelMatrix());
    renderer->SetMvpMatrix(&projection);
}

void CubismModelHandle::draw()
{
    auto* renderer = GetRenderer<Csm::Rendering::CubismRenderer_OpenGLES2>();
    if (renderer == nullptr)
    {
        throw std::runtime_error("Renderer is not initialized. Call create_renderer() first.");
    }

    renderer->DrawModel();
}

void CubismModelHandle::set_motion_event_callback(std::function<void(const std::string&)> callback)
{
    _motion_event_callback = std::move(callback);
}

void CubismModelHandle::set_motion_began_callback(std::function<void(const std::string&)> callback)
{
    _motion_began_callback = std::move(callback);
}

void CubismModelHandle::set_motion_finished_callback(std::function<void(const std::string&)> callback)
{
    _motion_finished_callback = std::move(callback);
}

void CubismModelHandle::update(float delta_time_seconds)
{
    EnsureModelLoaded(GetModel());

    if (delta_time_seconds < 0.0f)
    {
        throw std::out_of_range("delta_time_seconds must be non-negative.");
    }

    _motion_updated = false;

    GetModel()->LoadParameters();
    _motion_updated = _motionManager->UpdateMotion(GetModel(), delta_time_seconds);
    GetModel()->SaveParameters();
    _opacity = GetModel()->GetModelOpacity();
    _updateScheduler.OnLateUpdate(GetModel(), delta_time_seconds);
    GetModel()->Update();
}

std::vector<Csm::csmByte> CubismModelHandle::ReadBinaryFile(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary | std::ios::ate);

    if (!stream)
    {
        throw std::runtime_error("Failed to open file: " + path.string());
    }

    const std::streamsize size = stream.tellg();

    if (size < 0)
    {
        throw std::runtime_error("Failed to determine file size: " + path.string());
    }

    stream.seekg(0, std::ios::beg);

    std::vector<Csm::csmByte> buffer(static_cast<std::size_t>(size));

    if (!stream.read(reinterpret_cast<char*>(buffer.data()), size))
    {
        throw std::runtime_error("Failed to read file: " + path.string());
    }

    return buffer;
}

std::string CubismModelHandle::MotionKey(const std::string& group, int motion_index)
{
    return group + ":" + std::to_string(motion_index);
}

void CubismModelHandle::OnMotionBegan(Csm::ACubismMotion* motion)
{
    if (motion == nullptr)
    {
        return;
    }

    auto* self = static_cast<CubismModelHandle*>(motion->GetBeganMotionCustomData());
    if (self != nullptr)
    {
        self->DispatchMotionBegan(motion);
    }
}

void CubismModelHandle::OnMotionFinished(Csm::ACubismMotion* motion)
{
    if (motion == nullptr)
    {
        return;
    }

    auto* self = static_cast<CubismModelHandle*>(motion->GetFinishedMotionCustomData());
    if (self != nullptr)
    {
        self->DispatchMotionFinished(motion);
    }
}

void CubismModelHandle::ConfigureUpdaters()
{
    if (!_expressions.empty())
    {
        _updateScheduler.AddUpdatableList(CSM_NEW Csm::CubismExpressionUpdater(*_expressionManager));
    }

    if (_model_setting->GetEyeBlinkParameterCount() > 0)
    {
        _eyeBlink = Csm::CubismEyeBlink::Create(_model_setting);
        if (_eyeBlink != nullptr)
        {
            _updateScheduler.AddUpdatableList(CSM_NEW Csm::CubismEyeBlinkUpdater(_motion_updated, *_eyeBlink));
        }
    }

    _breath = Csm::CubismBreath::Create();
    if (_breath != nullptr)
    {
        using namespace Live2D::Cubism::Framework::DefaultParameterId;

        Csm::csmVector<Csm::CubismBreath::BreathParameterData> breath_parameters;
        auto* id_manager = Csm::CubismFramework::GetIdManager();

        breath_parameters.PushBack(Csm::CubismBreath::BreathParameterData(id_manager->GetId(ParamAngleX), 0.0f, 15.0f, 6.5345f, 0.5f));
        breath_parameters.PushBack(Csm::CubismBreath::BreathParameterData(id_manager->GetId(ParamAngleY), 0.0f, 8.0f, 3.5345f, 0.5f));
        breath_parameters.PushBack(Csm::CubismBreath::BreathParameterData(id_manager->GetId(ParamAngleZ), 0.0f, 10.0f, 5.5345f, 0.5f));
        breath_parameters.PushBack(Csm::CubismBreath::BreathParameterData(id_manager->GetId(ParamBodyAngleX), 0.0f, 4.0f, 15.5345f, 0.5f));
        breath_parameters.PushBack(Csm::CubismBreath::BreathParameterData(id_manager->GetId(ParamBreath), 0.5f, 0.5f, 3.2345f, 0.5f));
        _breath->SetParameters(breath_parameters);

        _updateScheduler.AddUpdatableList(CSM_NEW Csm::CubismBreathUpdater(*_breath));
    }

    if (_physics != nullptr)
    {
        _updateScheduler.AddUpdatableList(CSM_NEW Csm::CubismPhysicsUpdater(*_physics));
    }

    if (_pose != nullptr)
    {
        _updateScheduler.AddUpdatableList(CSM_NEW Csm::CubismPoseUpdater(*_pose));
    }

    _look = Csm::CubismLook::Create();
    if (_look != nullptr)
    {
        using namespace Live2D::Cubism::Framework::DefaultParameterId;

        Csm::csmVector<Csm::CubismLook::LookParameterData> look_parameters;
        auto* id_manager = Csm::CubismFramework::GetIdManager();

        look_parameters.PushBack(Csm::CubismLook::LookParameterData(id_manager->GetId(ParamAngleX), 30.0f));
        look_parameters.PushBack(Csm::CubismLook::LookParameterData(id_manager->GetId(ParamAngleY), 0.0f, 30.0f));
        look_parameters.PushBack(Csm::CubismLook::LookParameterData(id_manager->GetId(ParamAngleZ), 0.0f, 0.0f, -30.0f));
        look_parameters.PushBack(Csm::CubismLook::LookParameterData(id_manager->GetId(ParamBodyAngleX), 10.0f));
        look_parameters.PushBack(Csm::CubismLook::LookParameterData(id_manager->GetId(ParamEyeBallX), 1.0f));
        look_parameters.PushBack(Csm::CubismLook::LookParameterData(id_manager->GetId(ParamEyeBallY), 0.0f, 1.0f));
        _look->SetParameters(look_parameters);

        _updateScheduler.AddUpdatableList(CSM_NEW Csm::CubismLookUpdater(*_look, *_dragManager));
    }

    _updateScheduler.SortUpdatableList();
}

void CubismModelHandle::DispatchMotionBegan(Csm::ACubismMotion* motion)
{
    if (_motion_began_callback)
    {
        _motion_began_callback(MotionNameFor(motion));
    }
}

void CubismModelHandle::DispatchMotionFinished(Csm::ACubismMotion* motion)
{
    if (_motion_finished_callback)
    {
        _motion_finished_callback(MotionNameFor(motion));
    }
}

void CubismModelHandle::LoadFromManifest(const std::filesystem::path& model3_path)
{
    _manifest_path = std::filesystem::absolute(model3_path);
    _model_home_dir = _manifest_path.parent_path();

    if (!std::filesystem::exists(_manifest_path))
    {
        throw std::runtime_error("model3.json file does not exist: " + _manifest_path.string());
    }

    const std::vector<Csm::csmByte> manifest_buffer = ReadBinaryFile(_manifest_path);
    _model_setting = new Csm::CubismModelSettingJson(manifest_buffer.data(), static_cast<Csm::csmSizeInt>(manifest_buffer.size()));

    const std::filesystem::path moc_path = ResolveAssetPath(_model_home_dir, _model_setting->GetModelFileName());
    const std::vector<Csm::csmByte> moc_buffer = ReadBinaryFile(moc_path);
    LoadModel(moc_buffer.data(), static_cast<Csm::csmSizeInt>(moc_buffer.size()));

    Csm::csmMap<Csm::csmString, Csm::csmFloat32> layout;
    if (_model_setting->GetLayoutMap(layout) && GetModelMatrix() != nullptr)
    {
        GetModelMatrix()->SetupFromLayout(layout);
    }

    const Csm::csmInt32 expression_count = _model_setting->GetExpressionCount();
    for (Csm::csmInt32 index = 0; index < expression_count; ++index)
    {
        const std::filesystem::path expression_path = ResolveAssetPath(_model_home_dir, _model_setting->GetExpressionFileName(index));
        const std::vector<Csm::csmByte> expression_buffer = ReadBinaryFile(expression_path);
        Csm::ACubismMotion* expression = LoadExpression(
            expression_buffer.data(),
            static_cast<Csm::csmSizeInt>(expression_buffer.size()),
            _model_setting->GetExpressionName(index)
        );

        if (expression != nullptr)
        {
            _expressions[std::string(_model_setting->GetExpressionName(index))] = expression;
        }
    }

    for (Csm::csmInt32 index = 0; index < _model_setting->GetEyeBlinkParameterCount(); ++index)
    {
        _eye_blink_ids.PushBack(_model_setting->GetEyeBlinkParameterId(index));
    }

    for (Csm::csmInt32 index = 0; index < _model_setting->GetLipSyncParameterCount(); ++index)
    {
        _lip_sync_ids.PushBack(_model_setting->GetLipSyncParameterId(index));
    }

    for (Csm::csmInt32 group_index = 0; group_index < _model_setting->GetMotionGroupCount(); ++group_index)
    {
        const std::string group_name = _model_setting->GetMotionGroupName(group_index);
        const Csm::csmInt32 motion_count = _model_setting->GetMotionCount(group_name.c_str());

        for (Csm::csmInt32 motion_index = 0; motion_index < motion_count; ++motion_index)
        {
            const std::filesystem::path motion_path = ResolveAssetPath(
                _model_home_dir,
                _model_setting->GetMotionFileName(group_name.c_str(), motion_index)
            );
            const std::vector<Csm::csmByte> motion_buffer = ReadBinaryFile(motion_path);
            auto* motion = static_cast<Csm::CubismMotion*>(LoadMotion(
                motion_buffer.data(),
                static_cast<Csm::csmSizeInt>(motion_buffer.size()),
                MotionKey(group_name, motion_index).c_str(),
                nullptr,
                nullptr,
                _model_setting,
                group_name.c_str(),
                motion_index
            ));

            if (motion != nullptr)
            {
                motion->SetEffectIds(_eye_blink_ids, _lip_sync_ids);
                const std::string motion_key = MotionKey(group_name, motion_index);
                _motions[motion_key] = motion;
                _motion_names[motion] = motion_key;
            }
        }
    }

    const std::filesystem::path physics_path = ResolveAssetPath(_model_home_dir, _model_setting->GetPhysicsFileName());
    if (!physics_path.empty())
    {
        const std::vector<Csm::csmByte> physics_buffer = ReadBinaryFile(physics_path);
        LoadPhysics(physics_buffer.data(), static_cast<Csm::csmSizeInt>(physics_buffer.size()));
    }

    const std::filesystem::path pose_path = ResolveAssetPath(_model_home_dir, _model_setting->GetPoseFileName());
    if (!pose_path.empty())
    {
        const std::vector<Csm::csmByte> pose_buffer = ReadBinaryFile(pose_path);
        LoadPose(pose_buffer.data(), static_cast<Csm::csmSizeInt>(pose_buffer.size()));
    }

    const std::filesystem::path user_data_path = ResolveAssetPath(_model_home_dir, _model_setting->GetUserDataFile());
    if (!user_data_path.empty())
    {
        const std::vector<Csm::csmByte> user_data_buffer = ReadBinaryFile(user_data_path);
        LoadUserData(user_data_buffer.data(), static_cast<Csm::csmSizeInt>(user_data_buffer.size()));
    }

    ConfigureUpdaters();

    EnsureModelLoaded(GetModel());
}

std::string CubismModelHandle::IdToString(Csm::CubismIdHandle handle) const
{
    if (handle == nullptr)
    {
        return {};
    }

    return handle->GetString().GetRawString();
}

std::string CubismModelHandle::MotionNameFor(const Csm::ACubismMotion* motion) const
{
    const auto entry = _motion_names.find(motion);
    if (entry == _motion_names.end())
    {
        return {};
    }

    return entry->second;
}

void CubismModelHandle::MotionEventFired(const Csm::csmString& eventValue)
{
    if (_motion_event_callback)
    {
        _motion_event_callback(eventValue.GetRawString());
    }
}

} // namespace live2d::python
