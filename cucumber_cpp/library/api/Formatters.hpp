#ifndef API_FORMATTERS_HPP
#define API_FORMATTERS_HPP

#include "cucumber_cpp/library/formatter/Formatter.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include "cucumber_cpp/library/util/Broadcaster.hpp"
#include "nlohmann/json_fwd.hpp"
#include <functional>
#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <ostream>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace cucumber_cpp::library::api
{
    struct FormatterOption
    {
        explicit FormatterOption(std::string_view str);

        std::string name;
        std::string output;
    };

    struct RegisteredFormatter
    {
        std::function<std::unique_ptr<util::Listener>(support::SupportCodeLibrary&, util::Broadcaster&, const nlohmann::json& formatOptions, std::ostream&)> factory;
        bool hasOutput{ false };
    };

    struct Formatters
    {
        Formatters();

        template<class T>
        void RegisterFormatter(bool hasOutput = false);

        void RegisterFormatter(std::string name, RegisteredFormatter registeredFormatter);

        std::set<std::pair<std::string, bool>> GetAvailableFormatterNames() const;

        [[nodiscard]] std::list<std::unique_ptr<util::Listener>> EnableFormatters(const std::set<std::string, std::less<>>& format, const nlohmann::json& formatOptions, support::SupportCodeLibrary& supportCodeLibrary, util::Broadcaster& broadcaster, std::ostream& output = std::cout);

    private:
        std::map<std::string, RegisteredFormatter, std::less<>> availableFormatters;
        std::map<std::string, std::unique_ptr<std::ostream>, std::less<>> customOutputFiles;
    };

    ////////////////////
    // Implementation //
    ////////////////////

    template<class T>
    void Formatters::RegisterFormatter(bool hasOutput)
    {
        availableFormatters.try_emplace(T::name, RegisteredFormatter{ [](support::SupportCodeLibrary& supportCodeLibrary, util::Broadcaster& broadcaster, const nlohmann::json& formatOptions, std::ostream& output) -> std::unique_ptr<util::Listener>
                                                     {
                                                         return std::make_unique<T>(supportCodeLibrary, broadcaster, formatOptions, output);
                                                     },
                                                     hasOutput });
    }
}

#endif
