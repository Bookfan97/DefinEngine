#pragma once

namespace editor
{
    // Editor-owned viewport FBO (spec §5): color texture sampled by the viewport panel,
    // depth renderbuffer; recreated whenever the panel's displayed size changes.
    class ViewportFramebuffer
    {
    public:
        ViewportFramebuffer() = default;
        ~ViewportFramebuffer() { Destroy(); }
        ViewportFramebuffer(const ViewportFramebuffer&) = delete;
        ViewportFramebuffer& operator=(const ViewportFramebuffer&) = delete;

        void Ensure(int width, int height);
        void Destroy();

        unsigned int FboId() const { return m_fbo; }
        unsigned int ColorTexture() const { return m_color; }

    private:
        unsigned int m_fbo = 0;
        unsigned int m_color = 0;
        unsigned int m_depth = 0;
        int m_width = 0;
        int m_height = 0;
    };
}
