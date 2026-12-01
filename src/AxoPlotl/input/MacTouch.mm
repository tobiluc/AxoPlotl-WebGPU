#import <Cocoa/Cocoa.h>
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>
#include "Mouse.hpp"

@interface AxoTouchHandler : NSObject

- (void)handlePan:(NSPanGestureRecognizer*)gesture;

@end

@implementation AxoTouchHandler

- (void)handlePan:(NSPanGestureRecognizer*)gesture
{
    NSView* view = gesture.view;

    // Location in GLFW's content view, in points.
    NSPoint p = [gesture locationInView:view];

    // Convert to GLFW-style top-left coordinates.
    float x = (float)p.x;
    float y = (float)(view.bounds.size.height - p.y);

    switch (gesture.state)
    {
        case NSGestureRecognizerStateBegan:
            AxoPlotl::internal::Mouse::touch_begin(x, y);
            break;

        case NSGestureRecognizerStateChanged:
            AxoPlotl::internal::Mouse::touch_move(x, y);
            break;

        case NSGestureRecognizerStateEnded:
        case NSGestureRecognizerStateCancelled:
        case NSGestureRecognizerStateFailed:
            AxoPlotl::internal::Mouse::touch_end(x, y);
            break;

        default: break;
    }
}

@end

static AxoTouchHandler* touch_handler = nil;
static NSPanGestureRecognizer* touch_gesture = nil;

namespace AxoPlotl::internal
{

void install_mac_touch(GLFWwindow* window)
{
    NSWindow* ns_window = glfwGetCocoaWindow(window);
    NSView* view = ns_window.contentView;

    touch_handler = [[AxoTouchHandler alloc] init];

    touch_gesture = [[NSPanGestureRecognizer alloc]
        initWithTarget:touch_handler
        action:@selector(handlePan:)];

    [view addGestureRecognizer:touch_gesture];
}

void uninstall_mac_touch()
{
    if (touch_gesture)
    {
        [touch_gesture.view removeGestureRecognizer:touch_gesture];
        touch_gesture = nil;
    }

    touch_handler = nil;
}

}
