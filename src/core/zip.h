/**
 * @file
 * Reads and writes zip archives, as far as a `.hackcad` file needs it (A-FILE-1).
 *
 * Our own entries are stored without compression. Compressed ones are read too, because other programs write them.
 * Entries that nobody unpacks keep their bytes as they are in the file.
 */
#pragma once

#include "core/refusal.h"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace zip {

/** One file in an archive. */
struct Entry {
    std::string name;
    std::string data;            ///< As in the archive, maybe compressed.
    std::uint16_t method = 0;    ///< 0 for stored, 8 for deflate.
    std::uint16_t flags = 0x800; ///< Says that the name is UTF-8.
    std::uint16_t time = 0;
    std::uint16_t date = 0x21; ///< 1 January 1980, the earliest there is, so that equal documents give equal files.
    std::uint16_t made_by = 0;
    std::uint32_t attributes = 0;
    std::uint32_t crc = 0;
    std::uint32_t size = 0; ///< Unpacked.
};

/** The checksum that zip files use. */
std::uint32_t crc32(std::string_view bytes, std::uint32_t before = 0);

/**
 * The entries of an archive, in its order, still packed. Refuses bytes that are no zip file, archives that are damaged,
 * encrypted in their index, split or over 4 GB, and those with an entry that is there twice or that leads out of them.
 */
std::variant<std::vector<Entry>, core::Refusal> read(std::string_view bytes);

/** What an entry contains. Never makes more than `limit` bytes, whatever the entry claims. */
std::variant<std::string, core::Refusal> unpack(const Entry &entry, std::size_t limit);

/**
 * Unpacks deflate (RFC 1951) in pieces, which `take` gets in order and answers with whether to go on, so that memory stays small.
 * In a file of very many blocks it gets an empty piece now and then, so that a file without content can be stopped too.
 * False when the bytes are damaged, end too early, hold more than `size` bytes or were stopped; the pieces before that were given.
 */
bool inflate(std::string_view packed, std::uint64_t size, const std::function<bool(std::string_view)> &take);

/** An entry with this content, not compressed. */
Entry pack(std::string name, std::string content);

/** An archive with these entries; equal entries give equal bytes. Throws std::length_error over 4 GB. */
std::string write(const std::vector<Entry> &entries);

} // namespace zip
