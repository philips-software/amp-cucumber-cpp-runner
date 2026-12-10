#include "cucumber_cpp/library/api/Formatters.hpp"
#include "cucumber_cpp/library/formatter/ExternalFormatter.hpp"
#include "cucumber_cpp/library/formatter/JunitXmlFormatter.hpp"
#include "cucumber_cpp/library/formatter/MessageFormatter.hpp"
#include "cucumber_cpp/library/formatter/UsageFormatter.hpp"
#include "cucumber_cpp/library/support/SupportCodeLibrary.hpp"
#include "cucumber_cpp/library/util/Broadcaster.hpp"
#include "nlohmann/json.hpp"
#include "nlohmann/json_fwd.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <list>
#include <memory>
#include <ostream>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace cucumber_cpp::library::api
{
    namespace
    {
        nlohmann::json SubOptions(const nlohmann::json& formatOptions, const std::string& name)
        {
            return formatOptions.contains(name) ? formatOptions.at(name) : nlohmann::json::object();
        }
    }

    FormatterOption::FormatterOption(std::string_view str)
    {
        const auto colon = str.find(':');
        name = str.substr(0, colon);
        output = colon == std::string::npos ? "" : str.substr(colon + 1);
    }

    Formatters::Formatters()
    {
        RegisterFormatter("pretty", RegisteredFormatter{ [](support::SupportCodeLibrary&, util::Broadcaster& broadcaster, const nlohmann::json& formatOptions, std::ostream& output) -> std::unique_ptr<util::Listener>
                                        {
                                            return std::make_unique<formatter::ExternalFormatter>(broadcaster, formatter::MakePrettyPrinter(SubOptions(formatOptions, "pretty"), output));
                                        } });
        RegisterFormatter("summary", RegisteredFormatter{ [](support::SupportCodeLibrary&, util::Broadcaster& broadcaster, const nlohmann::json& formatOptions, std::ostream& output) -> std::unique_ptr<util::Listener>
                                         {
                                             return std::make_unique<formatter::ExternalFormatter>(broadcaster, formatter::MakeSummaryPrinter(SubOptions(formatOptions, "summary"), output));
                                         } });
        RegisterFormatter("progress", RegisteredFormatter{ [](support::SupportCodeLibrary&, util::Broadcaster& broadcaster, const nlohmann::json& formatOptions, std::ostream& output) -> std::unique_ptr<util::Listener>
                                          {
                                              return std::make_unique<formatter::ExternalFormatter>(broadcaster, formatter::MakeProgressPrinter(SubOptions(formatOptions, "progress"), output));
                                          } });
        RegisterFormatter("progressbar", RegisteredFormatter{ [](support::SupportCodeLibrary&, util::Broadcaster& broadcaster, const nlohmann::json& formatOptions, std::ostream& output) -> std::unique_ptr<util::Listener>
                                             {
                                                 return std::make_unique<formatter::ExternalFormatter>(broadcaster, formatter::MakeProgressBarPrinter(SubOptions(formatOptions, "progress-bar"), output));
                                             } });
        RegisterFormatter<formatter::JunitXmlFormatter>();
        RegisterFormatter<formatter::MessageFormatter>();
        RegisterFormatter<formatter::UsageFormatter>();
    }

    void Formatters::RegisterFormatter(std::string name, RegisteredFormatter registeredFormatter)
    {
        availableFormatters.try_emplace(std::move(name), std::move(registeredFormatter));
    }

    std::set<std::pair<std::string, bool>> Formatters::GetAvailableFormatterNames() const
    {
        std::set<std::pair<std::string, bool>> names;
        std::transform(availableFormatters.begin(), availableFormatters.end(), std::inserter(names, names.end()), [](const auto& pair) -> std::pair<std::string, bool>
            {
                return { pair.first, pair.second.hasOutput };
            });
        return names;
    }

    std::list<std::unique_ptr<util::Listener>> Formatters::EnableFormatters(const std::set<std::string, std::less<>>& format, const nlohmann::json& formatOptions, support::SupportCodeLibrary& supportCodeLibrary, util::Broadcaster& broadcaster, std::ostream& output)
    {
        std::list<std::unique_ptr<util::Listener>> activeFormatters;

        for (const auto& formatterName : format)
        {
            const FormatterOption option{ formatterName };

            if (option.output.empty())
                activeFormatters.emplace_back(availableFormatters.at(option.name).factory(supportCodeLibrary, broadcaster, formatOptions, output));
            else
            {
                const auto absolutePath = std::filesystem::absolute(std::filesystem::path{ option.output }).string();
                if (customOutputFiles.count(absolutePath) == 0)
                {
                    customOutputFiles.try_emplace(absolutePath, std::make_unique<std::ofstream>(absolutePath));
                }

                activeFormatters.emplace_back(availableFormatters.at(option.name).factory(supportCodeLibrary, broadcaster, formatOptions, *customOutputFiles.at(absolutePath)));
            }
        }

        return activeFormatters;
    }
}
