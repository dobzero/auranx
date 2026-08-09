// ReSharper disable CppUseStructuredBinding
#include "hos/horizon_os.h"
#include "fs/home_dirs.h"
#include "application.h"
#include "logger.h"

struct Auranx_ {
    Auranx_() : hos_system(dirs) {}
    [[maybe_unused]] Auranx::Application runtime_app{};
    Auranx::Fs::HomeDirs dirs{};
    Auranx::Hos::Horizon hos_system;

};

namespace Auranx {

class OptionList {
public:
    struct Option {
        std::string_view option_name{};
        char flag{};
        std::string_view default_option{};
        int32_t has_argument{};
        int32_t type{};

        struct Value {
            Value() : str_view(container.begin(), container.end()) {}
            std::inplace_vector<char, 80> container{};
            std::string_view str_view{};
            bool boolean{};
        } values{};
    };

    template<typename T, typename ... Args>
    T & OptionType(Args && ...args) {
        const auto option_it=options.emplace(options.end(), Option{args...});
        if constexpr (std::is_same_v<T, std::string_view>) {
            option_it->type=1;
            return option_it->values.str_view;
        } else if constexpr (std::is_same_v<T, bool>) {
            option_it->type=2;
            return option_it->values.boolean;
        }
        std::unreachable();
    }
    void ParseCli(std::vector<std::string_view> &&args_list);
private:
    std::list<Option> options{};
    std::vector<std::string_view> filenames;
};


void OptionList::ParseCli(std::vector<std::string_view> &&args_list) {
    for (const auto testable_arg:args_list) {
        if (!testable_arg.starts_with("-")) {
            filenames.push_back(testable_arg);
            continue;

        }
        auto test_arg=testable_arg;
        while (test_arg.starts_with("-"))
            test_arg.remove_prefix(1);

        for (auto &opt_ls : options) {
            if (!testable_arg.starts_with("--"))
                if (test_arg[0] != opt_ls.flag)
                    continue;
            if (!test_arg.starts_with(opt_ls.option_name))
                continue;

            std::string_view arg_option={};
            switch (opt_ls.has_argument) {
                case 2:
                    if (testable_arg.contains('='))
                        arg_option=testable_arg.substr(testable_arg.find('=')+1);
                case 1:
                    if (arg_option.empty())
                default:
                        arg_option=opt_ls.default_option;
                    break;
                case 4:
                    arg_option = "true";
            }
            switch (opt_ls.type) {
                default:
                case 1:
                    opt_ls.values.str_view = arg_option;
                    break;
                case 2:
                    opt_ls.values.boolean = arg_option == "true";
                    break;
            }
        }
    }
}


}



int main(const int argc, char *argv[]) {
    Auranx_ main_app;

    std::vector<std::string_view> options_list;
    for (const auto * values: Auranx::UnpackItems(argc, argv)) {
        options_list.emplace_back(values);
    }
    main_app.runtime_app.stdout_logger->buffering=false;
    Auranx::Success()("{} options passed to the application", options_list.size());

    Auranx::OptionList options_parser;
    const auto &global_homedir = options_parser.OptionType<bool>("use-global-home", 'H', "false", 4);
    const auto &enb_filters=options_parser.OptionType<std::string_view>(Auranx::OptionList::Option{.option_name="enable-filters", .has_argument=2});
    options_parser.ParseCli(std::move(options_list));


    if (!enb_filters.empty()) {
        main_app.hos_system.NullifyFilters();
    }
    for (const auto *filter : {"NSP", "NRO", "ELF"}) {
        if (enb_filters.contains(filter))
            main_app.hos_system.SetLoaderFilter([filter] {
                const auto filter_name=std::string_view(filter);
                if (filter_name == "NSP")
                    return Auranx::Loaders::LoaderType::Nsp;
                if (filter_name == "NRO")
                    return Auranx::Loaders::LoaderType::Nro;
                if (filter_name == "ELF")
                    return Auranx::Loaders::LoaderType::Elf;
                std::unreachable();
            }(), true);
    }

    if (global_homedir) {
        auto homedir = Auranx::Fs::GetHomeDir();
        homedir /= ".local/share/auranx";
        main_app.dirs=Auranx::Fs::HomeDirs(homedir);
    }
    main_app.dirs.RescanHome();
    main_app.hos_system.ReloadHos();

    main_app.hos_system.ListProcs();

    Auranx::Success()("horizon os is ready to load applications");

    main_app.hos_system.SortFirstApp();
    main_app.hos_system.DoLoad();
    main_app.hos_system.Start();

    using namespace std::chrono_literals;
    constexpr auto RunBy=5;
    Auranx::Info()("running by {} seconds by tick", RunBy);
    for (uint64_t count=0; count<RunBy; ++count) {
        std::this_thread::sleep_for(1s);
    }
    main_app.hos_system.Stop();
}
