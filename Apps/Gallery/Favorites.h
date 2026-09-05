#pragma once

#include <eacp/Core/Utils/Containers.h>
#include <eacp/Core/Utils/FilePath.h>

#include <string>

namespace Gallery
{
// The shaders somebody marked, named the way the corpus names them, in a JSON
// file of their own under the user's application data.
//
// The binary ships a second copy of that file. A first run - or a run after
// somebody threw the file away - writes the shipped list back out and reads
// that, so the gallery is never handed nothing at all and the file it wants is
// always there to be edited by hand afterwards.
//
// Every change is written as it is made. A gallery is a window somebody closes
// by quitting, and there is no later moment to be sure of.
class Favorites
{
public:
    Favorites();

    bool contains(const std::string& name) const;
    void toggle(const std::string& name);

    // Where the list lives. On screen at startup, because a file nobody can
    // find is a file nobody can edit.
    static eacp::FilePath file();

private:
    void write() const;

    eacp::Vector<std::string> marked;
};
} // namespace Gallery
