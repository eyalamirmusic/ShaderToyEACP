#include "Favorites.h"

#include <eacp/Core/Utils/Files.h>

#include <Miro/Json.h>
#include <ResEmbed/ResEmbed.h>

#include <iostream>

using namespace eacp;

namespace Gallery
{
namespace
{
constexpr auto listKey = "favorites";

// Names, out of whatever text was handed over. A file somebody edited into a
// shape this does not know is an empty list and a line on stderr, never a
// crash: the list is a convenience, and losing the gallery over it would be
// the worse trade. It says so rather than saying nothing, because a list that
// silently came back empty reads as a list that was lost.
Vector<std::string> parsed(const std::string& text)
{
    auto names = Vector<std::string> {};

    const auto document = Miro::Json::getParsedValue(text);
    const auto* list = document.isObject()
                           ? Miro::Json::find(document.asObject(), listKey)
                           : nullptr;

    if (list == nullptr || !list->isArray())
    {
        std::cerr << "Favorites: no \"" << listKey << "\" array in "
                  << Favorites::file().str() << ", starting empty" << std::endl;

        return names;
    }

    for (const auto& name: list->asArray())
        if (name.isString())
            names.addIfNotThere(name.asString());

    return names;
}

// The copy compiled into the binary, under the name the file on disk has -
// they are two copies of one document rather than two documents.
std::string shipped()
{
    return ResEmbed::get("Favorites.json", "GalleryResources").toString();
}
} // namespace

FilePath Favorites::file()
{
    return FilePath::appDataDirectory() / "ShaderToyEACP" / "Favorites.json";
}

Favorites::Favorites()
{
    const auto onDisk = Files::readFile(file());

    marked = parsed(onDisk.empty() ? shipped() : onDisk);

    // Written back rather than only remembered, so the next run reads a file
    // instead of falling back to the same default a second time. Through the
    // same writer every change goes through, which is what makes a recreated
    // file identical to a saved one whatever shape the embedded copy was in.
    if (onDisk.empty())
        write();
}

bool Favorites::contains(const std::string& name) const
{
    return marked.contains(name);
}

void Favorites::toggle(const std::string& name)
{
    if (marked.removeAllMatches(name) == 0)
        marked.add(name);

    write();
}

void Favorites::write() const
{
    auto list = Miro::Json::Array {};

    for (const auto& name: marked)
        list.add(Miro::Json::Value {name});

    auto document = Miro::Json::Object {};
    document[listKey] = std::move(list);

    const auto text = Miro::Json::print(document, 4) + "\n";
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(text.data());

    // A read-only home directory is a gallery that cannot remember, not a
    // gallery that stops - so the one thing that can fail here says so and
    // leaves the marks standing for as long as this run lasts.
    try
    {
        Files::writeFileAtomically(file(), {bytes, text.size()});
    }
    catch (const std::exception& error)
    {
        std::cerr << "Favorites: " << error.what() << std::endl;
    }
}
} // namespace Gallery
