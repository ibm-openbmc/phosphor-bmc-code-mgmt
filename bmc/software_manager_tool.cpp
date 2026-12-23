#include "code_updater_manager.hpp"
#include "msl_verify.hpp"

#include <CLI/CLI.hpp>
#include <phosphor-logging/lg2.hpp>
#include <sdeventplus/event.hpp>

int main(int argc, char** argv)
{
    namespace fs = std::filesystem;

    bool setMinLevel = false;
    bool resetMinLevel = false;
    bool ignoreMachineName = false;

    std::vector<std::string> codeUpdateArgs{};

    CLI::App app{"OpenBMC software manager tool"};

    app.add_flag(
        "--setminlevel", setMinLevel,
        "Set the minimum ship level to the running version of the system");
    app.add_flag("--resetminlevel", resetMinLevel,
                 "Reset the minimum ship level to allow a firmware dowgrade");
    app.add_flag(
        "--ignore_machine_name", ignoreMachineName,
        "Ignore the machine type to allow a firmware upgrade in the lab. For lab and testing purposes only.");
    app.add_option("--codeupdate", codeUpdateArgs,
                   "Perform code update with new image on specified path. "
                   "[Optional] set apply time (1 = immediate)")
        ->expected(1, 2)
        ->type_name("TARBALL_PATH [APPLY_TIME]");

    CLI11_PARSE(app, argc, argv);

    if (setMinLevel)
    {
        minimum_ship_level::set();
    }
    else if (resetMinLevel)
    {
        minimum_ship_level::reset();
    }
    else if (ignoreMachineName)
    {
        std::ofstream outputFile("/tmp/ignore-machine-name");
    }
    else if (!codeUpdateArgs.empty())
    {
        fs::path sourceImagePath = fs::path{codeUpdateArgs[0]};

#ifdef START_UPDATE_DBUS_INTEFACE

        bool immediateApplyTime =
            (codeUpdateArgs.size() > 1 && codeUpdateArgs[1] == "1");

        sdbusplus::async::context ctx;
        phosphor::software::manager::CodeUpdateManager manager(
            ctx, sourceImagePath, immediateApplyTime);
        ctx.run();

#else

        // Dbus constructs
        auto bus = sdbusplus::bus::new_default();

        // Get a default event loop
        auto event = sdeventplus::Event::get_default();

        phosphor::software::manager::CodeUpdateManager manager(
            bus, event, sourceImagePath);

        // Attach the bus to sd_event to service user requests
        bus.attach_event(event.get(), SD_EVENT_PRIORITY_NORMAL);
        event.loop();

#endif // START_UPDATE_DBUS_INTEFACE
    }
    else
    {
        std::cout << app.help("", CLI::AppFormatMode::All) << std::endl;
    }

    return 0;
}
