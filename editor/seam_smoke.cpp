#include <eng.h>
#include "render/ViewportFramebuffer.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <cstdio>
#include <vector>

// Seam smoke test (spec §10.3, made scriptable): drives Engine for exactly three
// frames and reads the FBO's pixels, proving the slice-1 seams without a GUI.
//
//   frame 1: camera override = ZERO matrices -> degenerate/clipped draws -> FBO stays
//            all-white. If the override were ignored, the identity default path would
//            draw the cube here and this read would fail. => proves the override seam.
//   frame 2: real lookAt/perspective override aimed at the cube -> non-white pixels.
//            Only possible if SetSceneRenderTarget routed the scene pass into this FBO.
//            => proves the FBO-target seam (and the whole render-to-texture path).
namespace
{
    constexpr int kSize = 64;

    int CountNonWhite(const std::vector<unsigned char>& rgb)
    {
        int count = 0;
        for (size_t i = 0; i + 2 < rgb.size(); i += 3)
        {
            if (rgb[i] < 250 || rgb[i + 1] < 250 || rgb[i + 2] < 250)
            {
                ++count;
            }
        }
        return count;
    }

    std::vector<unsigned char> ReadFbo(editor::ViewportFramebuffer& fbo)
    {
        std::vector<unsigned char> rgb(kSize * kSize * 3);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo.FboId());
        glReadPixels(0, 0, kSize, kSize, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
        glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        return rgb;
    }
}

class SmokeApp : public eng::Application
{
public:
    bool Init() override
    {
        auto& engine = eng::Engine::GetInstance();

        auto* scene = new eng::Scene();
        engine.SetScene(scene);
        auto* object = scene->CreateObject("Smoketest");
        object->AddComponent(new eng::MeshComponent(eng::Material::Load("materials/brick.mat"), eng::Mesh::CreateCube()));

        m_fbo.Ensure(kSize, kSize);
        if (m_fbo.FboId() == 0)
        {
            std::fprintf(stderr, "SEAM_SMOKE FAIL: FBO incomplete\n");
            m_failed = true;
            return false;
        }
        engine.SetSceneRenderTarget(m_fbo.FboId());
        glViewport(0, 0, kSize, kSize);

        // frame 1 draws with these: zero MVP => provably nothing rasterized
        engine.SetCameraOverride(glm::mat4(0.0f), glm::mat4(0.0f));
        return true;
    }

    void Update(float dt) override
    {
        auto& engine = eng::Engine::GetInstance();
        engine.GetScene()->Update(dt); // submissions for the upcoming frame

        if (m_frame == 1)
        {
            // frame 1 has drawn: must be all white => override seam consulted
            const int nonWhite = CountNonWhite(ReadFbo(m_fbo));
            if (nonWhite != 0)
            {
                std::fprintf(stderr, "SEAM_SMOKE FAIL: zero-override frame drew %d pixels\n", nonWhite);
                m_failed = true;
            }
            // frame 2 draws with a real camera aimed at the cube
            engine.SetCameraOverride(
                glm::lookAt(glm::vec3(0.0f, 1.0f, 4.0f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f)),
                glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 100.0f));
        }
        else if (m_frame == 2)
        {
            // frame 2 has drawn: non-white => scene pass landed in this FBO
            const int nonWhite = CountNonWhite(ReadFbo(m_fbo));
            if (nonWhite < 32)
            {
                std::fprintf(stderr, "SEAM_SMOKE FAIL: only %d non-white pixels in FBO\n", nonWhite);
                m_failed = true;
            }
            else
            {
                std::printf("SEAM_SMOKE PASS: override seam + FBO routing verified (%d pixels)\n", nonWhite);
            }
            SetNeedsToBeClosed(true); // Application method — Run checks it at loop top
        }
        ++m_frame;
    }

    void Render(float) override {} // engine binds framebuffer 0 before this; no UI here

    void Destroy() override
    {
        m_fbo.Destroy();
    }

    bool Failed() const { return m_failed; }

private:
    editor::ViewportFramebuffer m_fbo;
    int m_frame = 0;
    bool m_failed = false;
};

int main()
{
    SmokeApp* app = new SmokeApp();
    eng::Engine& engine = eng::Engine::GetInstance();
    engine.SetApplication(app);

    const bool ok = engine.Init(kSize, kSize);
    if (ok)
    {
        engine.Run();
    }
    const bool failed = app->Failed(); // read before Destroy deletes the application
    engine.Destroy();
    return (ok && !failed) ? 0 : 1;
}
