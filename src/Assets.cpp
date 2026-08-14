#include "Assets.h"

#include <Windows.h>
#include <objidl.h>
#include <propidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <filesystem>

#pragma comment(lib, "Msimg32.lib")
#pragma comment(lib, "Gdiplus.lib")

namespace radiance
{
    std::wstring ResolveAssetPath(const std::wstring& relativePath)
    {
        namespace fs = std::filesystem;
        const std::vector<fs::path> candidates = {
            fs::path(relativePath),
            fs::path(L"..") / relativePath,
            fs::path(L"..") / L".." / relativePath,
            fs::path(L"..") / L".." / L".." / relativePath
        };

        for (const fs::path& candidate : candidates)
        {
            std::error_code error;
            if (fs::exists(candidate, error)) return candidate.wstring();
        }
        return relativePath;
    }

    bool Texture::Load(const std::wstring& relativePath, int width, int height)
    {
        const std::wstring path = ResolveAssetPath(relativePath);
        std::error_code error;
        if (!std::filesystem::exists(path, error)) return false;

        auto image = std::make_unique<IMAGE>();
        loadimage(image.get(), path.c_str(), width, height, true);
        if (image->getwidth() <= 0 || image->getheight() <= 0) return false;
        auto mirrored = std::make_unique<IMAGE>(width, height);
        const DWORD* source = GetImageBuffer(image.get());
        DWORD* destination = GetImageBuffer(mirrored.get());
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x)
                destination[y * width + x] = source[y * width + (width - 1 - x)];
        image_ = std::move(image);
        mirroredImage_ = std::move(mirrored);
        return true;
    }

    bool Texture::CreateSolid(unsigned int argb)
    {
        auto image = std::make_unique<IMAGE>(1, 1);
        DWORD* pixel = GetImageBuffer(image.get());
        if (!pixel) return false;
        pixel[0] = argb;
        image_ = std::move(image);
        mirroredImage_.reset();
        return true;
    }

    void Texture::DrawCentered(float x, float y, unsigned char alpha, bool flipX) const
    {
        if (!image_) return;
        const IMAGE* source = flipX && mirroredImage_ ? mirroredImage_.get() : image_.get();
        const int width = source->getwidth();
        const int height = source->getheight();
        AlphaBlend(GetImageHDC(), static_cast<int>(x - width * 0.5f), static_cast<int>(y - height * 0.5f),
            width, height, GetImageHDC(const_cast<IMAGE*>(source)), 0, 0, width, height,
            { AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA });
    }

    void Texture::DrawStretched(int left, int top, int width, int height, unsigned char alpha) const
    {
        if (!image_ || width <= 0 || height <= 0) return;
        AlphaBlend(GetImageHDC(), left, top, width, height, GetImageHDC(image_.get()),
            0, 0, image_->getwidth(), image_->getheight(),
            { AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA });
    }

    void Texture::DrawRotatedCentered(float x, float y, float radians, unsigned char alpha) const
    {
        if (!image_) return;
        constexpr float RadiansToDegrees = 57.295779513f;
        const float degrees = radians * RadiansToDegrees;
        if (std::fabs(std::remainder(degrees, 360.0f)) < 0.01f)
        {
            DrawCentered(x, y, alpha);
            return;
        }
        // The actual user minidump showed IMAGE::IMAGE failing inside memset while
        // creating a NailFan rotation cache. Draw the source buffer through a
        // transient GDI+ transform instead: no rotated EasyX IMAGE and no growing
        // GDI object cache are created.
        static const ULONG_PTR gdiplusToken = []
        {
            ULONG_PTR token = 0;
            Gdiplus::GdiplusStartupInput input;
            if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) return ULONG_PTR{ 0 };
            return token;
        }();
        if (gdiplusToken == 0) return;
        const int width = image_->getwidth();
        const int height = image_->getheight();
        DWORD* pixels = GetImageBuffer(image_.get());
        if (!pixels || width <= 0 || height <= 0) return;
        Gdiplus::Bitmap bitmap(width, height, width * 4, PixelFormat32bppPARGB,
            reinterpret_cast<BYTE*>(pixels));
        Gdiplus::Graphics graphics(GetImageHDC());
        graphics.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
        graphics.SetCompositingQuality(Gdiplus::CompositingQualityHighSpeed);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
        graphics.TranslateTransform(x, y);
        graphics.RotateTransform(degrees);
        Gdiplus::ColorMatrix colorMatrix = {
            1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, alpha / 255.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 0.0f, 1.0f
        };
        Gdiplus::ImageAttributes attributes;
        attributes.SetColorMatrix(&colorMatrix, Gdiplus::ColorMatrixFlagsDefault,
            Gdiplus::ColorAdjustTypeBitmap);
        const Gdiplus::RectF destination(-width * 0.5f, -height * 0.5f,
            static_cast<float>(width), static_cast<float>(height));
        graphics.DrawImage(&bitmap, destination, 0.0f, 0.0f,
            static_cast<float>(width), static_cast<float>(height), Gdiplus::UnitPixel, &attributes);
    }

    bool AnimationClip::LoadSequence(const std::wstring& relativeFolder, int frameCount,
        int width, int height, float framesPerSecond, bool looping)
    {
        static std::unordered_map<std::wstring, std::vector<std::shared_ptr<Texture>>> cache;
        const std::wstring key = relativeFolder + L"|" + std::to_wstring(frameCount) + L"|" +
            std::to_wstring(width) + L"x" + std::to_wstring(height);
        const auto cached = cache.find(key);
        if (cached != cache.end())
            frames_ = cached->second;
        else
        {
            frames_.clear();
            for (int i = 0; i < frameCount; ++i)
            {
                auto texture = std::make_shared<Texture>();
                const std::wstring path = relativeFolder + L"/" + std::to_wstring(i) + L".png";
                if (texture->Load(path, width, height)) frames_.push_back(std::move(texture));
            }
            if (!frames_.empty()) cache.emplace(key, frames_);
        }

        frameDuration_ = 1.0f / std::max(1.0f, framesPerSecond);
        looping_ = looping;
        Reset();
        return !frames_.empty();
    }

    void AnimationClip::Reset()
    {
        elapsed_ = 0.0f;
        frameIndex_ = 0;
        finished_ = false;
    }

    void AnimationClip::Update(float deltaTime)
    {
        if (frames_.size() < 2) return;
        elapsed_ += deltaTime;
        while (elapsed_ >= frameDuration_)
        {
            elapsed_ -= frameDuration_;
            if (frameIndex_ + 1 < frames_.size()) ++frameIndex_;
            else if (looping_) frameIndex_ = 0;
            else
            {
                finished_ = true;
                elapsed_ = 0.0f;
                break;
            }
        }
    }

    void AnimationClip::DrawCentered(float x, float y, unsigned char alpha, bool flipX) const
    {
        if (!frames_.empty()) frames_[frameIndex_]->DrawCentered(x, y, alpha, flipX);
    }

    void AnimationClip::DrawRotatedCentered(float x, float y, float radians, unsigned char alpha) const
    {
        if (!frames_.empty()) frames_[frameIndex_]->DrawRotatedCentered(x, y, radians, alpha);
    }
}
