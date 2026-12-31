// TapeMachine 2 as module.wasm: the meters that the original's editor reads straight from the engine go to the page from here.

#include "../daf/readings_page.h"
#include "TapeMachineAccess.hpp"
#include "readings.h"

namespace
{
class Page final : public dusk_wclap::ReadingsPage<Readings>
{
public:
    explicit Page (DAF_NAMESPACE::Plugin& p) : ReadingsPage (kPresetFolder, kPresetExtension), plugin (&p) {}

private:
    Readings read() override
    {
        return { { tapeMachineGetInVuL (plugin), tapeMachineGetInVuR (plugin) }, { tapeMachineGetVuL (plugin), tapeMachineGetVuR (plugin) },
                 { tapeMachineGetInPeakL (plugin), tapeMachineGetInPeakR (plugin) }, { tapeMachineGetOutPeakL (plugin), tapeMachineGetOutPeakR (plugin) } };
    }

    DAF_NAMESPACE::Plugin* plugin;
};
} // namespace

std::unique_ptr<wclap_dpf::PageExtension> wclap_dpf::createPageExtension (DAF_NAMESPACE::Plugin& plugin) { return std::make_unique<Page> (plugin); }
