#include "ViewportFramebuffer.h"

#include <GL/glew.h>
#include <iostream>

namespace editor
{
    void ViewportFramebuffer::Ensure(int width, int height)
    {
        if (width < 1) width = 1;
        if (height < 1) height = 1;
        if (m_fbo && width == m_width && height == m_height)
        {
            return;
        }

        Destroy();

        glGenFramebuffers(1, &m_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

        glGenTextures(1, &m_color);
        glBindTexture(GL_TEXTURE_2D, m_color);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_color, 0);

        glGenRenderbuffers(1, &m_depth);
        glBindRenderbuffer(GL_RENDERBUFFER, m_depth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depth);

        const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        if (!complete)
        {
            std::cerr << "ERROR:VIEWPORT_FBO_INCOMPLETE" << std::endl;
        }

        m_width = width;
        m_height = height;
    }

    void ViewportFramebuffer::Destroy()
    {
        if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
        if (m_color) glDeleteTextures(1, &m_color);
        if (m_depth) glDeleteRenderbuffers(1, &m_depth);
        m_fbo = m_color = m_depth = 0;
        m_width = m_height = 0;
    }
}
