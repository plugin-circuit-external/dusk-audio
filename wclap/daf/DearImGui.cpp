// DAF's widget. The headers define GL_UNPACK_ROW_LENGTH, from which Dear ImGui concludes that there is such a setting: WebGL 1 has none.
#include "OpenGL.hpp"
#undef GL_UNPACK_ROW_LENGTH

#include "DearImGui.hpp"
#include "DearImGui/imgui_internal.h"

#include <algorithm>

namespace dusk_wclap
{
/** Dear ImGui takes one step of a click or key per frame, and a drag whose movement and release come within one frame does nothing. With a
    very quick drag or slow drawing that was lost, or came late, even after a state was loaded. So the editor goes through all waiting
    events, one after the other, before it draws once. */
template <typename Display>
void handleEvents (Display&& display)
{
    auto& context = *ImGui::GetCurrentContext();
    auto& queue = context.InputEventsQueue;
    const auto isStep = [] (const ImGuiInputEvent& event) { return event.Type != ImGuiInputEventType_MousePos; };
    const auto time = context.IO.DeltaTime;

    for (int pass = 0; pass < 100 && context.FrameCount > 0 && std::any_of (queue.begin(), queue.end(), isStep); ++pass)
    {
        ImVector<ImGuiInputEvent> later;
        const auto step = std::find_if (queue.begin(), queue.end(), isStep);
        if (step != queue.begin() && step->Type == ImGuiInputEventType_MouseButton && ! step->MouseButton.Down)
        {
            for (auto* event = step; event != queue.end(); ++event)
                later.push_back (*event);
            queue.resize ((int) (step - queue.begin()));
        }

        context.IO.DeltaTime = 1.0e-5f; // the frame that is drawn has the time
        ImGui::NewFrame();
        display();
        ImGui::EndFrame();
        for (const auto& event : later)
            queue.push_back (event);
    }
    context.IO.DeltaTime = time;
}
} // namespace dusk_wclap

// ImGuiWidget::onDisplay() calls it right before the frame
#define onImGuiPrepareFrame() onImGuiPrepareFrame(), dusk_wclap::handleEvents ([this] { this->onImGuiDisplay(); })
#include "../../external/DAF/widgets/imgui/DearImGui.cpp"
#undef onImGuiPrepareFrame
