#include "cucumber_cpp/library/api/Gherkin.hpp"
#include "cucumber/gherkin/AstBuilder.hpp"
#include "cucumber/gherkin/Dialect.hpp"
#include "cucumber/gherkin/Exceptions.hpp"
#include "cucumber/gherkin/IdGenerator.hpp"
#include "cucumber/gherkin/Parser.hpp"
#include "cucumber/gherkin/PickleCompiler.hpp"
#include "cucumber/gherkin/TokenScanner.hpp"
#include "cucumber/gherkin/Utils.hpp"
#include "cucumber/messages/GherkinDocument.hpp"
#include "cucumber/messages/ParseError.hpp"
#include "cucumber/messages/Pickle.hpp"
#include "cucumber/messages/Source.hpp"
#include "cucumber/messages/SourceReference.hpp"
#include "cucumber_cpp/library/support/Types.hpp"
#include "cucumber_cpp/library/util/Broadcaster.hpp"
#include <list>
#include <memory>
#include <string>
#include <utility>

namespace cucumber_cpp::library::api
{
    namespace
    {
        // The Gherkin parser has no setter for its initial language, and its matcher keeps the
        // language of the previously parsed document. Start every document with the default language.
        class DefaultLanguageParser final : public cucumber::gherkin::Parser<cucumber::gherkin::AstBuilder>
        {
        public:
            DefaultLanguageParser(cucumber::gherkin::IdGeneratorPtr idGenerator, const std::string& language)
                : Parser{ std::move(idGenerator) }
                , language{ language }
            {}

        protected:
            void parse(ContextType& context) override
            {
                const auto& dialects = cucumber::gherkin::AllKeywords();
                if (dialects.count(language) == 0)
                    throw cucumber::gherkin::NoSuchLanguageError{ language, cucumber::messages::Location{ 1, 1 } };

                cucumber::gherkin::TokenScanner defaultLanguageScanner{ "# language: " + language + "\n" };
                auto token = defaultLanguageScanner.Read();
                context.matcher.MatchLanguage(token);

                Parser::parse(context);
            }

        private:
            std::string language;
        };
    }

    std::list<support::PickleSource> CollectPickles(const support::RunOptions::Sources& sources, cucumber::gherkin::IdGeneratorPtr idGenerator, util::Broadcaster& broadcaster)
    {
        std::list<support::PickleSource> pickleSources;

        DefaultLanguageParser parser{ idGenerator, sources.language };

        for (const auto& path : sources.paths)
        {
            const auto uri = path.string();
            const auto data = cucumber::gherkin::Slurp(path.string());

            broadcaster.BroadcastEvent([&uri, &data](cucumber::messages::Envelope& envelope)
                {
                    cucumber::messages::Source source{};
                    source.uri = uri;
                    source.data = data;
                    envelope.source = std::move(source);
                });

            try
            {
                auto ast = std::make_shared<const cucumber::messages::GherkinDocument>(parser.Parse(uri, data));
                broadcaster.BroadcastEvent([&ast](cucumber::messages::Envelope& envelope)
                    {
                        envelope.gherkinDocument = *ast;
                    });

                cucumber::gherkin::PickleCompiler pc(idGenerator);
                pc.Compile(*ast, uri, [&pickleSources, ast, &broadcaster](const cucumber::messages::Pickle& pickle)
                    {
                        pickleSources.push_back(support::PickleSource{
                            std::make_shared<const cucumber::messages::Pickle>(pickle),
                            ast,
                        });

                        broadcaster.BroadcastEvent([&pickle](cucumber::messages::Envelope& envelope)
                            {
                                envelope.pickle = pickle;
                            });
                    });
            }
            catch (const cucumber::gherkin::CompositeParserError& compositeError)
            {
                for (const auto& error : compositeError.Errors())
                    broadcaster.BroadcastEvent([&uri, &error](cucumber::messages::Envelope& envelope)
                        {
                            cucumber::messages::SourceReference sourceReference;
                            sourceReference.uri = uri;
                            sourceReference.location = error->Location();

                            cucumber::messages::ParseError parseError;
                            parseError.source = std::move(sourceReference);
                            parseError.message = error->what();

                            envelope.parseError = std::move(parseError);
                        });
            }
            catch (const cucumber::gherkin::ParserError& error)
            {
                broadcaster.BroadcastEvent([&uri, &error](cucumber::messages::Envelope& envelope)
                    {
                        cucumber::messages::SourceReference sourceReference;
                        sourceReference.uri = uri;
                        sourceReference.location = error.Location();

                        cucumber::messages::ParseError parseError;
                        parseError.source = std::move(sourceReference);
                        parseError.message = error.what();

                        envelope.parseError = std::move(parseError);
                    });
            }
        }

        return pickleSources;
    }
}
