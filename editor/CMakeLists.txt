cmake_minimum_required(VERSION 3.10)
project(Editor)

set(PROJECT_SOURCE_FILES
    main.cpp
    EditorApplication.cpp
    EditorApplication.h
    render/ViewportFramebuffer.cpp
    render/ViewportFramebuffer.h
    camera/EditorCamera.h
    input/EditorInput.h
)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCE_FILES})

# Engine transitively provides GLFW/GLEW/GLM; imgui is linked here only (spec §3)
target_link_libraries(${PROJECT_NAME}
    Engine
    imgui
)

# Seam smoke test (spec §10.3): three frames, reads FBO pixels — no GUI needed
add_executable(SeamSmoke
    seam_smoke.cpp
    render/ViewportFramebuffer.cpp
)
target_link_libraries(SeamSmoke Engine)
