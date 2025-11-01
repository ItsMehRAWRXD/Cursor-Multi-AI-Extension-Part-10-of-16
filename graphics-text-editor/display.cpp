#include "graphics_wrapper.h"

void GraphicsWrapper::display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glViewport(0, 0, width, height);
    
    // Setup left view projection
    setup_left_view_projection();
    
    // Render left view content
    render_left_view();
    
    // Setup right view projection (if dual pane)
    setup_right_view_projection();
    
    // Render right view content
    render_right_view();
    
    SwapBuffers(hdc);
}

void GraphicsWrapper::setup_left_view_projection() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, width/2, height, 0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void GraphicsWrapper::setup_right_view_projection() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(width/2, width, height, 0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void GraphicsWrapper::render_left_view() {
    // Left pane rendering
    glViewport(0, 0, width/2, height);
}

void GraphicsWrapper::render_right_view() {
    // Right pane rendering
    glViewport(width/2, 0, width/2, height);
}