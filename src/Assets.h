#pragma once

#include <graphics.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace radiance
{
    class Texture final
    {
    public:
        bool Load(const std::wstring& relativePath, int width, int height);
        bool CreateSolid(unsigned int argb);
        bool IsLoaded() const { return image_ != nullptr; }
        int Width() const { return image_ ? image_->getwidth() : 0; }
        int Height() const { return image_ ? image_->getheight() : 0; }
        void DrawCentered(float x, float y, unsigned char alpha = 255, bool flipX = false) const;
        void DrawStretched(int left, int top, int width, int height, unsigned char alpha = 255) const;
        void DrawRotatedCentered(float x, float y, float radians, unsigned char alpha = 255) const;

    private:
        std::unique_ptr<IMAGE> image_;
        std::unique_ptr<IMAGE> mirroredImage_;
    };

    class AnimationClip final
    {
    public:
        bool LoadSequence(const std::wstring& relativeFolder, int frameCount,
            int width, int height, float framesPerSecond, bool looping = true);

        void Reset();
        void Update(float deltaTime);
        void DrawCentered(float x, float y, unsigned char alpha = 255, bool flipX = false) const;
        void DrawRotatedCentered(float x, float y, float radians, unsigned char alpha = 255) const;
        bool IsLoaded() const { return !frames_.empty(); }
        bool IsFinished() const { return finished_; }
        float Duration() const { return frameDuration_ * static_cast<float>(frames_.size()); }

    private:
        std::vector<std::shared_ptr<Texture>> frames_;
        float frameDuration_ = 0.1f;
        float elapsed_ = 0.0f;
        std::size_t frameIndex_ = 0;
        bool looping_ = true;
        bool finished_ = false;
    };

    std::wstring ResolveAssetPath(const std::wstring& relativePath);
}
