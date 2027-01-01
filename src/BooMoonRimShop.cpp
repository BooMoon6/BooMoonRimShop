// Native workshop page extension. Layouts and entry points adapted from
// Maze Speedworks 1.3.9 and Engine n' Drivetrain Swaps (see THIRD-PARTY-NOTICES.txt).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <span>
#include <string>
#include <vector>

namespace {
constexpr std::uint32_t build = 0x6AF783D4;
constexpr std::uint32_t rearSlot = 0xCD3C05E8;
constexpr std::uint32_t rearRimSizeSlot = 0x8CBB1281;
constexpr std::uint32_t mainRimSlot = 0x5FBD8E4D;
constexpr std::uint32_t frontRimSizeSlot = 0xC603838C;
constexpr std::uint32_t fullEnginePage = 0x4F831ED0;
constexpr std::uint32_t partsPageType = 0xF797A3D8;
constexpr std::uintptr_t shopPagesOffset = 0xABB8E50;
constexpr std::uintptr_t catalogueOffset = 0xAB83EB8;
constexpr std::uintptr_t catalogueBaseOffset = 0xAB83EC0;
constexpr std::uintptr_t itemDatabaseOffset = 0xABB75A0;
constexpr std::uintptr_t costDatabaseOffset = 0xABB9AA8;
constexpr std::uintptr_t stockDatabaseOffset = 0xABB81F8;
constexpr std::uintptr_t unlockSetOffset = 0xA922F90;
constexpr std::uintptr_t partsInGroupOffset = 0x4AAF800;
constexpr std::uintptr_t partsInSlotOffset = 0x3817190;
constexpr std::uintptr_t partsInShopSlotOffset = 0x3817A10;
constexpr std::uintptr_t slotCallerOffset = 0x4AB067A;
constexpr std::uintptr_t shopSlotCallerOffset = 0x4AB08DE;
constexpr std::uintptr_t fittedPartsOffset = 0x4E68150;
constexpr std::uintptr_t allocateOffset = 0x4D9C140;
constexpr std::uintptr_t freeOffset = 0x4D9C130;

constexpr std::uint32_t nameHash(const char* name) {
    std::uint32_t hash = 0;
    for (; *name; ++name) {
        hash += static_cast<unsigned char>(*name);
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    return hash + (hash << 15);
}

constexpr auto legacyWheelsMenu = nameHash("workshop_tuning_wheels_menu");
constexpr auto wheelsMenu = nameHash("workshop_menu_tyres");
constexpr auto engineMenu = nameHash("workshop_menu_engine");
constexpr auto rearPage = nameHash("maze_phoenix_rear_rims_page");
constexpr auto rearText = nameHash("maze_phoenix_rear_rims_text");
constexpr auto rearGroup = nameHash("maze_phoenix_rear_rims_group");
constexpr auto sizePage = nameHash("maze_phoenix_rear_rim_sizes_page");
constexpr auto sizeText = nameHash("maze_phoenix_rear_rim_sizes_text");
constexpr auto sizeGroup = nameHash("maze_phoenix_rear_rim_sizes_group");
constexpr auto allPage = nameHash("maze_all_rims_page");
constexpr auto allText = nameHash("maze_all_rims_text");
constexpr auto allGroup = nameHash("maze_all_rims_group");
constexpr auto unnamedRimLabel = nameHash("maze_all_rims_unnamed");
constexpr auto frontSizePage = nameHash("maze_front_rim_sizes_page");
constexpr auto frontSizeText = nameHash("maze_front_rim_sizes_text");
constexpr auto frontSizeGroup = nameHash("maze_front_rim_sizes_group");
struct RimRecord {
    std::uint32_t part, donorPart, item, label;
    const char* name;
    std::uint32_t pairedRearPart{};
};
#include "RearRimCatalogue.h"
#include "RearRimSizes.h"
#include "AllRimsCatalogue.h"

constexpr auto weightReductionItem = nameHash("workshop_tuning_item_masa5");
constexpr std::uint32_t sideCameraItem = 0x8E14171F; // Maze's bulletproof glass category
constexpr std::uint32_t fallbackRimPart = 0x302A45FF;
constexpr std::uint32_t driveTemplateItem = 0xA374FAA5;
constexpr std::uint32_t driveTemplatePart = 0x85D084F4;
constexpr std::uint32_t stockTransmission = 0x14A41567;

struct ShopPage {
    std::uint32_t id, type, flags, text;
    std::byte unknown[8];
    ShopPage** pages;
    std::uint16_t pageCount, pageCapacity;
    void* items;
    std::uint16_t itemCount, itemCapacity;
};
struct ShopLayout {
    std::uint32_t id;
    ShopPage** pages;
    std::uint16_t pageCount;
    std::byte unknown[0x16];
};
struct ShopPages {
    std::byte unknown[0x10];
    ShopLayout* layouts;
    std::uint16_t count;
};
struct PartDefinition {
    void* methods;
    std::uint32_t id, slot, item;
};
struct CatalogueEntry {
    std::byte unknown[0x10];
    PartDefinition* definition;
    std::byte padding[8];
    std::uint32_t id;
};
struct Catalogue {
    std::byte unknown[0x14];
    std::uint32_t count;
    std::uint32_t* offsets;
};
struct FittedParts {
    std::byte unknown[0x350];
    std::uint32_t model;
};
struct PartGroup {
    const std::uint32_t* parts;
    std::uint32_t count, elementSize;
};
struct TableRows {
    std::uint32_t* data;
    std::uint16_t count, capacity;
};
struct Stock {
    std::byte unknown[0x30];
    TableRows items;
    std::byte padding[0x30];
};
struct StockDatabase {
    std::byte unknown[0x18];
    Stock* stocks;
    std::uint16_t count;
};
struct ItemText {
    std::uint32_t type;
    std::uint32_t* labels;
    std::uint16_t count;
};
struct ShopItem {
    std::byte unknown[0x10];
    ItemText* texts;
    std::uint16_t textCount;
};
struct ItemContent {
    std::uint32_t item;
    std::uint32_t data[11];
};
struct ItemBundle {
    std::byte unknown[0x20];
    ItemContent* contents;
    std::uint16_t count;
};
struct ItemKind {
    std::uint32_t id;
    std::uint32_t unknown;
    void* category;
    std::uint32_t sameId, categoryId;
};
template<class T> struct GameArray {
    std::uint32_t capacity, count;
    T* items;
};

static_assert(sizeof(ShopLayout) == 0x28 && sizeof(ShopPage) == 0x38);
static_assert(offsetof(ShopPage, items) == 0x28);
static_assert(offsetof(CatalogueEntry, id) == 0x20);
static_assert(offsetof(FittedParts, model) == 0x350);
static_assert(sizeof(Stock) == 0x70 && sizeof(ItemContent) == 0x30);

using GroupFn = void* (*)(PartGroup*, std::uint32_t);
using SlotFn = void* (*)(std::uint32_t, std::uint32_t, GameArray<std::uint32_t>*);
using ShopSlotFn = void* (*)(std::uint32_t, std::uint32_t, void*, GameArray<CatalogueEntry*>*);
using InstallFn = int (*)(HMODULE, void*, void*, void**, const void*, int);
using RemoveFn = BOOL (*)(int);
using LabelFn = BOOL (*)(std::uint32_t, const char*);

HMODULE module;
std::byte* image;
HMODULE viceHook;
InstallFn install;
RemoveFn removeHook;
LabelFn label;
GroupFn originalGroup;
SlotFn originalSlot;
ShopSlotFn originalShopSlot;
struct Choices {
    std::vector<std::uint32_t> ids;
    std::vector<CatalogueEntry*> entries;
};
Choices rearRims, rearSizes, allRims, frontSizes;
struct RimPage {
    std::uint32_t page, text, group, shopSlot;
    Choices* choices;
    const char* title;
};
constexpr RimPage rimPages[] = {
    {rearPage, rearText, rearGroup, rearSlot, &rearRims, "Rear Rims"},
    {sizePage, sizeText, sizeGroup, rearRimSizeSlot, &rearSizes, "Rear Rim Size"},
    {allPage, allText, allGroup, mainRimSlot, &allRims, "All Rims"},
    {frontSizePage, frontSizeText, frontSizeGroup, frontRimSizeSlot, &frontSizes, "Front Rim Size"},
};
struct PageWords { const char* title; const char* description; };
struct MenuLanguage {
    const wchar_t* code;
    const char* logCode;
    PageWords pages[std::size(rimPages)];
};
constexpr MenuLanguage menuLanguages[] = {
    {L"pt", "pt-BR", {
        {"Aros traseiros", "Altera o estilo dos aros traseiros."},
        {"Tamanho do aro traseiro", "Altera o diâmetro do aro traseiro e mantém o diâmetro externo do pneu."},
        {"Todos os aros", "Escolha um estilo de aro para o carro."},
        {"Tamanho do aro dianteiro", "Altera o diâmetro do aro dianteiro e mantém o diâmetro externo do pneu."},
    }},
    {L"en", "en", {
        {"Rear Rims", "Change the style of the rear rims."},
        {"Rear Rim Size", "Change the rear rim diameter while keeping the tyre's outer diameter."},
        {"All Rims", "Choose a rim style for the car."},
        {"Front Rim Size", "Change the front rim diameter while keeping the tyre's outer diameter."},
    }},
    {L"es", "es", {
        {"Llantas traseras", "Cambia el estilo de las llantas traseras."},
        {"Tamaño de la llanta trasera", "Cambia el diámetro de la llanta trasera y conserva el diámetro exterior del neumático."},
        {"Todas las llantas", "Elige un estilo de llanta para el coche."},
        {"Tamaño de la llanta delantera", "Cambia el diámetro de la llanta delantera y conserva el diámetro exterior del neumático."},
    }},
    {L"fr", "fr", {
        {"Jantes arrière", "Change le style des jantes arrière."},
        {"Taille de la jante arrière", "Modifie le diamètre de la jante arrière en conservant le diamètre extérieur du pneu."},
        {"Toutes les jantes", "Choisissez un style de jante pour la voiture."},
        {"Taille de la jante avant", "Modifie le diamètre de la jante avant en conservant le diamètre extérieur du pneu."},
    }},
    {L"de", "de", {
        {"Hintere Felgen", "Ändert den Stil der hinteren Felgen."},
        {"Hintere Felgengröße", "Ändert den hinteren Felgendurchmesser bei gleichem Reifenaußendurchmesser."},
        {"Alle Felgen", "Wähle einen Felgenstil für das Auto."},
        {"Vordere Felgengröße", "Ändert den vorderen Felgendurchmesser bei gleichem Reifenaußendurchmesser."},
    }},
    {L"pl", "pl", {
        {"Tylne felgi", "Zmienia styl tylnych felg."},
        {"Rozmiar tylnej felgi", "Zmienia średnicę tylnej felgi, zachowując zewnętrzną średnicę opony."},
        {"Wszystkie felgi", "Wybierz styl felg dla samochodu."},
        {"Rozmiar przedniej felgi", "Zmienia średnicę przedniej felgi, zachowując zewnętrzną średnicę opony."},
    }},
};
struct Hook {
    int id{};
    unsigned char* target{};
    void* stub{};
    LONG64 previous{};
    LONG64 patched{};
};
std::array<Hook, 3> hooks{};
std::array<wchar_t, 32768> logPath{};
volatile LONG registered;
volatile LONG catalogueReady;

void log(const char* message) {
    if (!logPath[0]) return;
    if (auto* file = _wfopen(logPath.data(), L"a")) {
        std::fprintf(file, "%s\n", message);
        std::fclose(file);
    }
}

const MenuLanguage& mazeLanguage(const wchar_t* ini) {
    wchar_t code[16]{};
    GetPrivateProfileStringW(L"Language", L"Use", L"auto", code, std::size(code), ini);
    if (_wcsicmp(code, L"auto") == 0) {
        GetPrivateProfileStringW(L"Language", L"Found", L"pt", code, std::size(code), ini);
    }
    for (const auto& language : menuLanguages) {
        if (_wcsicmp(language.code, code) == 0) return language;
    }
    return menuLanguages[0];
}

void setMenuLabels(const MenuLanguage& language) {
    for (std::size_t index = 0; index < std::size(rimPages); ++index) {
        label(rimPages[index].page, language.pages[index].title);
        label(rimPages[index].text, language.pages[index].description);
    }
    char status[96]{};
    std::snprintf(status, sizeof(status), "Native workshop titles set for %s: %s / %s.",
        language.logCode, language.pages[0].title, language.pages[2].title);
    log(status);
}

template<class T> T exported(const char* name) {
    return reinterpret_cast<T>(GetProcAddress(viceHook, name));
}
template<class T> T game(std::uintptr_t offset) {
    return reinterpret_cast<T>(image + offset);
}

bool readable(const void* address, std::size_t size) {
    MEMORY_BASIC_INFORMATION page{};
    if (!address || !VirtualQuery(address, &page, sizeof(page)) || page.State != MEM_COMMIT ||
        (page.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    const auto start = reinterpret_cast<std::uintptr_t>(address);
    const auto base = reinterpret_cast<std::uintptr_t>(page.BaseAddress);
    return size <= page.RegionSize - (start - base);
}

CatalogueEntry* findPart(std::uint32_t id) {
    const auto* table = *game<Catalogue**>(catalogueOffset);
    auto* base = *game<std::byte**>(catalogueBaseOffset);
    if (!readable(table, sizeof(Catalogue)) || !base || table->count > 2000000 ||
        !readable(table->offsets, table->count * sizeof(std::uint32_t))) return nullptr;
    std::uint32_t low = 0, high = table->count;
    while (low < high) {
        const auto mid = low + (high - low) / 2;
        const auto offset = table->offsets[mid];
        auto* entry = reinterpret_cast<CatalogueEntry*>(base + offset);
        if (!offset || !readable(entry, sizeof(CatalogueEntry))) return nullptr;
        if (entry->id == id) return entry;
        if (entry->id < id) low = mid + 1;
        else high = mid;
    }
    return nullptr;
}

struct Template { std::uint32_t item, part; };
struct Sale {
    const RimRecord* rim;
    CatalogueEntry* entry;
    Template donor;
    Template rear{};
    std::uint32_t nativeNameItem{};
    std::uint32_t labelOverride{};
};
struct PendingRow {
    const Sale* sale;
    const std::uint32_t* source;
    Template donor;
};
struct TablePatch {
    TableRows* table;
    const std::uint32_t* original;
    std::uint32_t* replacement;
    std::uint16_t originalCount;
    std::uint16_t count;
};

bool tableReadable(const TableRows* table, std::size_t stride) {
    return readable(table, sizeof(TableRows)) &&
        readable(table->data, table->count * stride * sizeof(std::uint32_t));
}

const std::uint32_t* findRow(const TableRows* table, std::size_t stride, std::uint32_t key) {
    std::size_t lo = 0, hi = table->count;
    while (lo < hi) {
        const auto mid = lo + (hi - lo) / 2;
        const auto* row = table->data + mid * stride;
        if (row[0] == key) return row;
        if (row[0] < key) lo = mid + 1;
        else hi = mid;
    }
    return nullptr;
}

template<class T> T* copyList(const T* source, std::size_t count) {
    auto* result = static_cast<T*>(HeapAlloc(GetProcessHeap(), 0, count * sizeof(T)));
    if (result) std::memcpy(result, source, count * sizeof(T));
    return result;
}

bool localizeRow(std::uint32_t* row, std::uint32_t labelId) {
    auto* item = reinterpret_cast<ShopItem*>(row);
    if (!item->textCount || item->textCount > 32 ||
        !readable(item->texts, item->textCount * sizeof(ItemText))) return false;
    auto* texts = copyList(item->texts, item->textCount);
    if (!texts) return false;
    for (unsigned i = 0; i < item->textCount; ++i) {
        auto& text = texts[i];
        if (!text.count) continue;
        if (text.count > 64 || !readable(text.labels, text.count * sizeof(std::uint32_t))) return false;
        auto* names = copyList(text.labels, text.count);
        if (!names) return false;
        names[0] = labelId;
        text.labels = names;
    }
    item->texts = texts;
    return true;
}

bool isolated(const std::uint32_t* row, const Template& donor) {
    const auto* bundle = reinterpret_cast<const ItemBundle*>(row);
    return bundle && bundle->count == 1 && readable(bundle->contents, sizeof(ItemContent)) &&
        (bundle->contents[0].item == donor.item || bundle->contents[0].item == donor.part);
}

bool isolateBundle(std::uint32_t* row, const PendingRow& pending) {
    if (!isolated(row, pending.donor)) return false;
    auto* bundle = reinterpret_cast<ItemBundle*>(row);
    const auto& sale = *pending.sale;
    const bool paired = sale.rear.part != 0;
    const auto count = paired ? 2u : 1u;
    auto* content = static_cast<ItemContent*>(HeapAlloc(GetProcessHeap(), 0, count * sizeof(ItemContent)));
    if (!content) return false;
    const auto& rim = *sale.rim;
    const Template targets[] = {{rim.item, rim.part}, sale.rear};
    for (unsigned i = 0; i < count; ++i) {
        content[i] = *bundle->contents;
        content[i].item = content[i].item == pending.donor.item ? targets[i].item : targets[i].part;
        for (auto& word : content[i].data) {
            if (word == pending.donor.item) word = targets[i].item;
            else if (word == pending.donor.part) word = targets[i].part;
        }
    }
    bundle->contents = content;
    bundle->count = static_cast<std::uint16_t>(count);
    return true;
}

enum class RowKind { kind, name, bundle, other };

bool stageRows(TableRows* table, std::size_t stride, std::vector<PendingRow>& pending,
    RowKind kind, const ItemKind* camera, std::vector<TablePatch>& patches) {
    if (pending.empty()) return true;
    if (pending.size() > static_cast<unsigned>(UINT16_MAX - table->count)) return false;
    std::sort(pending.begin(), pending.end(), [](const auto& a, const auto& b) {
        return a.sale->rim->item < b.sale->rim->item;
    });
    const auto count = static_cast<std::uint16_t>(table->count + pending.size());
    const auto bytes = stride * sizeof(std::uint32_t);
    auto* replacement = static_cast<std::uint32_t*>(VirtualAlloc(nullptr, count * bytes,
        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!replacement) return false;
    unsigned original = 0;
    auto* row = replacement;
    for (const auto& next : pending) {
        const auto& rim = *next.sale->rim;
        while (original < table->count && table->data[original * stride] < rim.item) {
            std::memcpy(row, table->data + original++ * stride, bytes);
            row += stride;
        }
        if (original < table->count && table->data[original * stride] == rim.item) {
            VirtualFree(replacement, 0, MEM_RELEASE);
            return false;
        }
        std::memcpy(row, next.source, bytes);
        for (std::size_t i = 0; i < stride; ++i) {
            if (row[i] == next.donor.item) row[i] = rim.item;
            else if (row[i] == next.donor.part) row[i] = rim.part;
        }
        if (kind == RowKind::kind) {
            auto* type = reinterpret_cast<ItemKind*>(row);
            type->category = camera->category;
            type->categoryId = camera->categoryId;
        }
        const auto& sale = *next.sale;
        if ((kind == RowKind::name && !sale.nativeNameItem &&
                !localizeRow(row, sale.labelOverride ? sale.labelOverride : rim.label)) ||
            (kind == RowKind::bundle && !isolateBundle(row, next))) {
            VirtualFree(replacement, 0, MEM_RELEASE);
            return false;
        }
        row += stride;
    }
    const auto remaining = table->count - original;
    if (remaining) std::memcpy(row, table->data + original * stride, remaining * bytes);
    patches.push_back({table, table->data, replacement, table->count, count});
    return true;
}

bool addUnlocks(std::span<const Sale> sales) {
    constexpr std::uintptr_t findOffset = 0x93E950, addOffset = 0x2B24F80;
    constexpr std::uintptr_t lockOffset = 0x4B40, unlockOffset = 0x4D9DAB0;
    constexpr std::array<unsigned char, 7> findBytes{0x56,0x57,0x53,0x48,0x83,0xEC,0x20};
    constexpr std::array<unsigned char, 7> addBytes{0x41,0x57,0x41,0x56,0x41,0x54,0x56};
    constexpr std::array<unsigned char, 7> lockBytes{0x41,0x57,0x41,0x56,0x56,0x57,0x55};
    constexpr std::array<unsigned char, 7> unlockBytes{0x48,0x8B,0x01,0xFF,0x49,0x10,0x75};
    const auto known = [](std::uintptr_t offset, const auto& bytes) {
        auto* address = image + offset;
        return readable(address, bytes.size()) && std::memcmp(address, bytes.data(), bytes.size()) == 0;
    };
    auto* set = *game<std::byte**>(unlockSetOffset);
    if (!readable(set, 0x30) || !known(findOffset, findBytes) || !known(addOffset, addBytes) ||
        !known(lockOffset, lockBytes) || !known(unlockOffset, unlockBytes)) return false;
    const auto find = game<std::uint8_t* (*)(void*, std::uint32_t)>(findOffset);
    const auto add = game<std::uint8_t* (*)(void*, std::uint32_t)>(addOffset);
    game<void (*)(void*)>(lockOffset)(set + 0x28);
    const auto* copyFlags = find(set, stockTransmission);
    const auto flags = copyFlags ? *copyFlags : 0;
    bool ready = flags != 0;
    if (ready) {
        for (const auto& sale : sales) {
            if (find(set, sale.rim->item)) continue;
            auto* newFlags = add(set, sale.rim->item);
            if (newFlags) *newFlags = flags;
            else ready = false;
        }
    }
    game<void (*)(void*)>(unlockOffset)(set + 0x28);
    return ready;
}

bool registerCatalogue(void (*wait)(DWORD), bool& retry) {
    retry = false;
    for (const auto& page : rimPages) *page.choices = {};
    constexpr std::array<std::size_t, 5> stride{0x68 / 4, 0x30 / 4, 0x40 / 4, 0x28 / 4, 0x20 / 4};
    constexpr std::array<std::uintptr_t, 5> offsets{0x58, 0x110, 0x18, 0x30, 0x90};
    constexpr std::array<RowKind, 5> kinds{RowKind::kind, RowKind::name, RowKind::bundle, RowKind::other, RowKind::other};
    constexpr Template drive{driveTemplateItem, driveTemplatePart};
    auto* itemDb = *game<std::byte**>(itemDatabaseOffset);
    auto* costDb = *game<std::byte**>(costDatabaseOffset);
    auto* stock = *game<StockDatabase**>(stockDatabaseOffset);
    if (!readable(itemDb, 0x120) || !readable(costDb, 0xA0) || !readable(stock, sizeof(StockDatabase)) ||
        !readable(stock->stocks, sizeof(Stock) * stock->count)) return false;
    std::array<TableRows*, 5> tables{};
    for (std::size_t i = 0; i < tables.size(); ++i) {
        tables[i] = reinterpret_cast<TableRows*>((i < 2 ? itemDb : costDb) + offsets[i]);
        if (!tableReadable(tables[i], stride[i])) return false;
    }
    const auto donorFor = [&](std::uint32_t partId) -> Template {
        if (!partId) return {};
        const auto* part = findPart(partId);
        if (!part || !readable(part->definition, sizeof(PartDefinition)) ||
            part->definition->slot != mainRimSlot || !part->definition->item) return {};
        const Template donor{part->definition->item, partId};
        if (!findRow(tables[0], stride[0], donor.item) || !findRow(tables[1], stride[1], donor.item) ||
            !isolated(findRow(tables[2], stride[2], donor.item), donor) ||
            !findRow(tables[3], stride[3], donor.item)) return {};
        return donor;
    };
    const auto fallback = donorFor(fallbackRimPart);
    if (!fallback.item) {
        log("The retail wheel fallback could not be validated.");
        return false;
    }
    auto* camera = reinterpret_cast<const ItemKind*>(findRow(tables[0], stride[0], weightReductionItem));
    if (!camera) camera = reinterpret_cast<const ItemKind*>(findRow(tables[0], stride[0], sideCameraItem));
    if (!camera || !camera->category) {
        log("The Weight Reduction side camera is unavailable.");
        return false;
    }

    std::vector<Sale> sales;
    sales.reserve(std::size(catalogue) + std::size(sizeCatalogue) +
        std::size(allRimCatalogue) + std::size(frontSizeCatalogue));
    unsigned scanned = 0;
    const auto collect = [&](std::span<const RimRecord> parts, std::uint32_t slot, Choices& result) {
        result.ids.reserve(parts.size());
        result.entries.reserve(parts.size());
        for (const auto& rim : parts) {
            if (++scanned % 24 == 0) wait(0);
            auto* entry = findPart(rim.part);
            if (!entry || !readable(entry->definition, sizeof(PartDefinition)) ||
                entry->definition->slot != slot) continue;
            auto donor = donorFor(rim.donorPart);
            Template rear{};
            std::uint32_t nativeNameItem = 0, labelOverride = 0;
            if (slot == mainRimSlot) {
                labelOverride = unnamedRimLabel;
                if (rim.pairedRearPart) {
                    const auto match = std::find_if(sales.begin(), sales.end(), [&](const auto& sale) {
                        return sale.rim->part == rim.pairedRearPart;
                    });
                    if (match != sales.end()) {
                        rear = {match->rim->item, match->rim->part};
                        labelOverride = match->rim->label;
                    }
                }
                const auto* name = reinterpret_cast<const ShopItem*>(
                    findRow(tables[1], stride[1], entry->definition->item));
                if (name && name->textCount && name->textCount <= 32 &&
                    readable(name->texts, name->textCount * sizeof(ItemText)) &&
                    std::any_of(name->texts, name->texts + name->textCount, [](const auto& text) {
                        return text.count && readable(text.labels, sizeof(std::uint32_t)) && text.labels[0];
                    })) {
                    nativeNameItem = entry->definition->item;
                }
            }
            sales.push_back({&rim, entry, donor.item ? donor : fallback, rear, nativeNameItem, labelOverride});
            result.ids.push_back(rim.part);
            result.entries.push_back(entry);
        }
    };
    collect(catalogue, rearSlot, rearRims);
    collect(sizeCatalogue, rearRimSizeSlot, rearSizes);
    collect(allRimCatalogue, mainRimSlot, allRims);
    collect(frontSizeCatalogue, frontRimSizeSlot, frontSizes);
    if (std::any_of(std::begin(rimPages), std::end(rimPages), [](const auto& page) { return page.choices->ids.empty(); })) {
        log("One or more rim slots could not be validated.");
        return false;
    }

    std::vector<TablePatch> patches;
    std::vector<PendingRow> pending;
    pending.reserve(sales.size());
    auto fail = [&patches](const char* reason) {
        for (const auto& patch : patches) VirtualFree(patch.replacement, 0, MEM_RELEASE);
        log(reason);
        return false;
    };
    for (std::size_t i = 0; i < tables.size(); ++i) {
        pending.clear();
        for (const auto& sale : sales) {
            // Names are supplied by this add-on. Use the verified Steel name layout;
            // some rim donors use empty or model-specific shop name records.
            auto donor = i == 1 ? fallback : sale.donor;
            if (i == 1 && sale.nativeNameItem) donor = {sale.nativeNameItem, sale.rim->part};
            auto* record = findRow(tables[i], stride[i], donor.item);
            if (!record && i == 4) {
                donor = fallback;
                record = findRow(tables[i], stride[i], donor.item);
            }
            if (record) pending.push_back({&sale, record, donor});
        }
        if ((i < 4 && pending.size() != sales.size()) ||
            !stageRows(tables[i], stride[i], pending, kinds[i], camera, patches)) {
            char message[128]{};
            std::snprintf(message, sizeof(message), "Could not stage rear-rim shop table %zu (%zu/%zu templates).",
                i, pending.size(), sales.size());
            return fail(message);
        }
        wait(0);
    }
    bool stockForEveryRim = sales.empty();
    for (unsigned i = 0; i < stock->count; ++i) {
        if (i && i % 64 == 0) wait(0);
        auto* table = &stock->stocks[i].items;
        if (!tableReadable(table, 6) || !table->count) continue;
        const auto* generic = findRow(table, 6, drive.item);
        pending.clear();
        for (const auto& sale : sales) {
            const auto* source = findRow(table, 6, sale.donor.item);
            if (source) pending.push_back({&sale, source, sale.donor});
            else if (generic) pending.push_back({&sale, generic, drive});
        }
        stockForEveryRim |= pending.size() == sales.size();
        if (!stageRows(table, 6, pending, RowKind::other, nullptr, patches)) {
            return fail("Could not stage the rear-rim stock records.");
        }
    }
    for (const auto& patch : patches) {
        if (patch.table->data != patch.original || patch.table->count != patch.originalCount) {
            retry = true;
            return fail("A workshop table changed while the catalogue was prepared; retry after Maze finishes loading.");
        }
    }
    if (!stockForEveryRim || (!sales.empty() && !addUnlocks(sales))) {
        return fail("Could not unlock or stock the whole rear-rim catalogue.");
    }
    for (const auto& patch : patches) {
        InterlockedExchangePointer(reinterpret_cast<void**>(&patch.table->data), patch.replacement);
        patch.table->capacity = patch.table->count = patch.count;
    }
    label(unnamedRimLabel, "Aro");
    // The loader has a fixed label budget. Register both size menus before the style labels.
    for (const auto& rim : sizeCatalogue) label(rim.label, rim.name);
    for (const auto& rim : frontSizeCatalogue) label(rim.label, rim.name);
    unsigned refusedNames = 0;
    for (const auto& sale : sales) {
        sale.entry->definition->item = sale.rim->item;
        if (sale.entry->definition->slot == rearSlot && !label(sale.rim->label, sale.rim->name)) ++refusedNames;
    }
    const auto paired = std::count_if(sales.begin(), sales.end(), [](const auto& sale) { return sale.rear.part != 0; });
    char status[250]{};
    std::snprintf(status, sizeof(status),
        "Catalogued %zu/%zu rear rims, %zu/%zu rear sizes, %zu/%zu All Rims (%zu matched pairs) and %zu/%zu front sizes; camera %08X.",
        rearRims.ids.size(), std::size(catalogue), rearSizes.ids.size(), std::size(sizeCatalogue),
        allRims.ids.size(), std::size(allRimCatalogue), static_cast<std::size_t>(paired),
        frontSizes.ids.size(), std::size(frontSizeCatalogue), camera->categoryId);
    log(status);
    const auto nativeNames = std::count_if(sales.begin(), sales.end(), [](const auto& sale) {
        return sale.nativeNameItem != 0;
    });
    const auto genericNames = std::count_if(sales.begin(), sales.end(), [](const auto& sale) {
        return !sale.nativeNameItem && sale.labelOverride == unnamedRimLabel;
    });
    std::snprintf(status, sizeof(status), "All Rims names: %zu native, %zu generic. Rear style labels refused: %u.",
        static_cast<std::size_t>(nativeNames), static_cast<std::size_t>(genericNames), refusedNames);
    log(status);
    InterlockedExchange(&catalogueReady, 1);
    return true;
}

std::uint32_t workshopVehicleModel(std::uint32_t vehicle) {
    if (!vehicle) return 0;
    const auto* fitted = game<const FittedParts* (*)(std::uint32_t)>(fittedPartsOffset)(vehicle);
    return readable(fitted, sizeof(FittedParts)) ? fitted->model : 0;
}

bool workshopCaller(std::uintptr_t offset, const void* direct) {
    const auto* expected = image + offset;
    if (direct == expected) return true;
    void* callers[8]{};
    const auto count = RtlCaptureStackBackTrace(1, 8, callers, nullptr);
    for (unsigned i = 0; i < count; ++i) if (callers[i] == expected) return true;
    return false;
}

template<class T> bool addChoices(GameArray<T>* list, const std::vector<T>& items) {
    if (!list || list->count > list->capacity || list->capacity > 16384 ||
        (list->count && !readable(list->items, list->count * sizeof(T)))) return false;
    const auto needed = list->count + static_cast<std::uint32_t>(items.size());
    if (needed > list->capacity || !list->items) {
        const auto allocate = game<void* (*)(std::size_t, std::size_t)>(allocateOffset);
        const auto release = game<void (*)(void*)>(freeOffset);
        auto* replacement = static_cast<T*>(allocate(alignof(T), needed * sizeof(T)));
        if (!replacement) return false;
        if (list->count) std::memcpy(replacement, list->items, list->count * sizeof(T));
        if (list->items && static_cast<void*>(list->items) != list + 1) release(list->items);
        list->items = replacement;
        list->capacity = needed;
    }
    for (const auto item : items) {
        bool exists = false;
        for (std::uint32_t i = 0; i < list->count; ++i) exists |= list->items[i] == item;
        if (!exists) list->items[list->count++] = item;
    }
    return true;
}

void logWorkshopChoices(const RimPage& page, std::uint32_t model, std::uint32_t count, bool shop) {
    static LONG lastModels[2][std::size(rimPages)]{};
    if (InterlockedExchange(&lastModels[shop][&page - rimPages], static_cast<LONG>(model)) != static_cast<LONG>(model)) {
        char status[150]{};
        std::snprintf(status, sizeof(status), "%s query returned %u %s choices for vehicle %08X.",
            shop ? "Shop" : "Parts", count, page.title, model);
        log(status);
    }
}

void* getGroup(PartGroup* out, std::uint32_t group) {
    if (out && InterlockedCompareExchange(&catalogueReady, 0, 0)) {
        for (const auto& page : rimPages) {
            if (page.group != group) continue;
            const auto& ids = page.choices->ids;
            *out = {ids.data(), static_cast<std::uint32_t>(ids.size()), sizeof(std::uint32_t)};
            return out;
        }
    }
    return originalGroup(out, group);
}

const RimPage* menuForSlot(std::uint32_t slot) {
    for (const auto& page : rimPages) if (page.shopSlot == slot) return &page;
    return nullptr;
}

void* getSlot(std::uint32_t vehicle, std::uint32_t slot, GameArray<std::uint32_t>* out) {
    auto* result = originalSlot(vehicle, slot, out);
    const auto* page = menuForSlot(slot);
    if (page && out && InterlockedCompareExchange(&catalogueReady, 0, 0) &&
        workshopCaller(slotCallerOffset, __builtin_return_address(0))) {
        const auto model = workshopVehicleModel(vehicle);
        if (model && addChoices(out, page->choices->ids)) logWorkshopChoices(*page, model, out->count, false);
    }
    return result;
}
void* getShopSlot(std::uint32_t vehicle, std::uint32_t slot, void* shops, GameArray<CatalogueEntry*>* out) {
    auto* result = originalShopSlot(vehicle, slot, shops, out);
    const auto* page = menuForSlot(slot);
    if (page && out && InterlockedCompareExchange(&catalogueReady, 0, 0) &&
        workshopCaller(shopSlotCallerOffset, __builtin_return_address(0))) {
        const auto model = workshopVehicleModel(vehicle);
        if (model && addChoices(out, page->choices->entries)) logWorkshopChoices(*page, model, out->count, true);
    }
    return result;
}

void* reserveNear(const unsigned char* address) {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    const auto step = static_cast<std::uintptr_t>(info.dwAllocationGranularity);
    const auto origin = reinterpret_cast<std::uintptr_t>(address) & ~(step - 1);
    for (std::uintptr_t delta = step; delta < 0x70000000; delta += step) {
        for (const auto candidate : {origin + delta, origin > delta ? origin - delta : 0}) {
            MEMORY_BASIC_INFORMATION page{};
            auto* position = reinterpret_cast<void*>(candidate);
            if (position && VirtualQuery(position, &page, sizeof(page)) && page.State == MEM_FREE) {
                if (auto* stub = VirtualAlloc(position, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) return stub;
            }
        }
    }
    return nullptr;
}

bool exchangeBranch(unsigned char* target, LONG64 expected, LONG64 replacement) {
    DWORD protect{};
    if (!VirtualProtect(target, sizeof(LONG64), PAGE_EXECUTE_READWRITE, &protect)) return false;
    const bool changed = InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(target), replacement, expected) == expected;
    if (changed) FlushInstructionCache(GetCurrentProcess(), target, sizeof(LONG64));
    DWORD ignored{};
    VirtualProtect(target, sizeof(LONG64), protect, &ignored);
    return changed;
}

bool executable(const void* address) {
    MEMORY_BASIC_INFORMATION region{};
    if (!readable(address, 1) || !VirtualQuery(address, &region, sizeof(region))) return false;
    const DWORD permissions = region.Protect & 0xff;
    return permissions == PAGE_EXECUTE || permissions == PAGE_EXECUTE_READ ||
        permissions == PAGE_EXECUTE_READWRITE || permissions == PAGE_EXECUTE_WRITECOPY;
}

template<class Fn> Hook attach(std::uintptr_t offset, const std::array<unsigned char, 7>& expected,
    Fn handler, Fn& original) {
    auto* target = game<unsigned char*>(offset);
    if (!readable(target, 8)) return {};
    auto** next = reinterpret_cast<void**>(&original);
    int id = 0;
    if (std::memcmp(target, expected.data(), expected.size()) == 0) {
        id = install(module, target, reinterpret_cast<void*>(handler), next, expected.data(), expected.size());
    }
    if (id > 0 && !original) {
        removeHook(id);
        return {};
    }
    if (id > 0) return {id};

    // ViceHook refuses another owner for its registered dispatch address. Preserve its
    // existing E9 destination as the original callback and only replace that branch.
    if (reinterpret_cast<std::uintptr_t>(target) % 8 || *target != 0xE9) return {};
    LONG64 previous{};
    std::memcpy(&previous, target, sizeof(previous));
    std::array<unsigned char, 8> bytes{};
    std::memcpy(bytes.data(), &previous, bytes.size());
    if (bytes[0] != 0xE9) return {};
    std::int32_t oldDisplacement{};
    std::memcpy(&oldDisplacement, bytes.data() + 1, sizeof(oldDisplacement));
    const auto afterBranch = reinterpret_cast<std::intptr_t>(target) + 5;
    auto* previousTarget = reinterpret_cast<void*>(afterBranch + oldDisplacement);
    if (previousTarget == target || previousTarget == reinterpret_cast<void*>(handler) || !executable(previousTarget)) return {};
    auto* stub = static_cast<unsigned char*>(reserveNear(target));
    if (!stub) return {};
    const auto distance = reinterpret_cast<std::intptr_t>(stub) - afterBranch;
    if (distance < std::numeric_limits<std::int32_t>::min() || distance > std::numeric_limits<std::int32_t>::max()) {
        VirtualFree(stub, 0, MEM_RELEASE);
        return {};
    }
    const unsigned char jump[] = {0xFF, 0x25, 0, 0, 0, 0};
    auto* destination = reinterpret_cast<void*>(handler);
    std::memcpy(stub, jump, sizeof(jump));
    std::memcpy(stub + sizeof(jump), &destination, sizeof(destination));
    DWORD ignored{};
    if (!VirtualProtect(stub, 4096, PAGE_EXECUTE_READ, &ignored) ||
        !FlushInstructionCache(GetCurrentProcess(), stub, 4096)) {
        VirtualFree(stub, 0, MEM_RELEASE);
        return {};
    }
    const auto displacement = static_cast<std::int32_t>(distance);
    std::memcpy(bytes.data() + 1, &displacement, sizeof(displacement));
    LONG64 patched{};
    std::memcpy(&patched, bytes.data(), bytes.size());
    InterlockedExchangePointer(next, previousTarget);
    if (!exchangeBranch(target, previous, patched)) {
        InterlockedExchangePointer(next, nullptr);
        VirtualFree(stub, 0, MEM_RELEASE);
        return {};
    }
    return {-1, target, stub, previous, patched};
}

void rollbackHooks() {
    for (auto it = hooks.rbegin(); it != hooks.rend(); ++it) {
        if (it->id > 0) removeHook(it->id);
        if (it->id < 0) exchangeBranch(it->target, it->patched, it->previous);
        // Keep any published dispatch stub alive for a call already in flight.
    }
}

bool validPages(const ShopPage* direct) {
    return readable(direct, sizeof(ShopPage)) && direct->pageCount <= 256 &&
        (!direct->pageCount || readable(direct->pages, direct->pageCount * sizeof(ShopPage*)));
}
ShopPage* child(const ShopPage* node, std::uint32_t id) {
    if (!validPages(node)) return nullptr;
    for (unsigned i = 0; i < node->pageCount; ++i) {
        auto* page = node->pages[i];
        if (validPages(page) && page->id == id) return page;
    }
    return nullptr;
}

bool addPage(ShopPage* wheels, const ShopPage* engine,
    std::uint32_t pageId, std::uint32_t description, std::uint32_t group, std::uint32_t slot) {
    if (child(wheels, pageId) || !validPages(wheels) || !validPages(engine)) return false;
    const auto count = wheels->pageCount;
    // The host keeps the old menu pointer arrays alive, including when another add-on reloads.
    const auto bytes = sizeof(ShopPage) * 2 + (count + 2) * sizeof(ShopPage*);
    auto* storage = static_cast<std::byte*>(VirtualAlloc(nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!storage) return false;
    auto* page = reinterpret_cast<ShopPage*>(storage);
    auto* leaf = page + 1;
    auto** pageList = reinterpret_cast<ShopPage**>(leaf + 1);
    auto** subpage = pageList + count + 1;
    *page = *engine;
    page->id = pageId;
    page->text = description;
    page->pages = subpage;
    page->pageCount = page->pageCapacity = 1;
    // Do not clone the Full Engine stock action into this page.
    page->items = nullptr;
    page->itemCount = page->itemCapacity = 0;
    *subpage = leaf;
    leaf->id = group;
    leaf->type = partsPageType;
    leaf->text = slot;
    if (count) std::memcpy(pageList, wheels->pages, count * sizeof(ShopPage*));
    pageList[count] = page;
    wheels->pages = pageList;
    wheels->pageCount = wheels->pageCapacity = count + 1;
    return true;
}

int addRearPages(ShopPage* wheels, const ShopPage* engine) {
    int added = 0;
    for (const auto& page : rimPages) added += addPage(wheels, engine, page.page, page.text, page.group, page.shopSlot);
    return added;
}

int visit(ShopPage* parent, unsigned depth, bool publish) {
    if (!validPages(parent)) return 0;
    // Maze 1.5 moved Full Engine under Engine and renamed its peer Wheels & Tyres menu.
    if (auto* wheels = child(parent, wheelsMenu)) {
        if (auto* engine = child(child(parent, engineMenu), fullEnginePage)) {
            return publish ? addRearPages(wheels, engine) : 1;
        }
    }
    if (auto* wheels = child(parent, legacyWheelsMenu)) {
        if (auto* engine = child(parent, fullEnginePage)) {
            return publish ? addRearPages(wheels, engine) : 1;
        }
    }
    if (!depth) return 0;
    int added = 0;
    for (unsigned i = 0; i < parent->pageCount; ++i) added += visit(parent->pages[i], depth - 1, publish);
    return added;
}

int visitShopLayouts(bool publish) {
    auto* shops = *game<ShopPages**>(shopPagesOffset);
    if (!readable(shops, sizeof(ShopPages)) || shops->count > 128 ||
        !readable(shops->layouts, shops->count * sizeof(ShopLayout))) return 0;
    int added = 0;
    for (unsigned i = 0; i < shops->count; ++i) {
        const auto& layout = shops->layouts[i];
        if (layout.pageCount > 128 || !readable(layout.pages, layout.pageCount * sizeof(ShopPage*))) continue;
        for (unsigned j = 0; j < layout.pageCount; ++j) added += visit(layout.pages[j], 2, publish);
    }
    return added;
}

void run() {
    log("BooMoonRimShop: starting.");
    const auto wait = exported<void (*)(DWORD)>("scriptWait");
    const auto getImage = exported<void* (*)(std::size_t*)>("getGameImage");
    const auto getVersion = exported<std::uint32_t (*)()>("getGameVersion");
    install = exported<InstallFn>("hookInstall");
    removeHook = exported<RemoveFn>("hookRemove");
    label = exported<LabelFn>("textLabelSet");
    if (!wait || !getImage || !getVersion || !install || !removeHook || !label) {
        log("Required ViceHook functions are missing.");
        return;
    }
    std::size_t imageSize = 0;
    for (unsigned attempt = 0; attempt < 60 && !image; ++attempt) {
        image = static_cast<std::byte*>(getImage(&imageSize));
        if (!image) wait(500);
    }
    if (!image || getVersion() != build || imageSize <= shopPagesOffset + sizeof(void*)) {
        log("Unsupported game image. Requires GTA VI 1.0.2.1.");
        return;
    }
    for (unsigned attempt = 0; attempt < 120 && !findPart(fallbackRimPart); ++attempt) wait(500);
    // The renamed ASI can start before Maze. Wait for its shop pages before chaining hooks.
    for (unsigned attempt = 0; !visitShopLayouts(false); ++attempt) {
        if (attempt == 120) {
            log("Maze Speed Works workshop pages were not available. BooMoonRimShop was left disabled.");
            return;
        }
        wait(500);
    }
    HMODULE pinned{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&run), &pinned)) {
        log("Could not keep the add-on loaded. Page left disabled.");
        return;
    }
    hooks[0] = attach(partsInGroupOffset, {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x4C}, getGroup, originalGroup);
    if (hooks[0].id) hooks[1] = attach(partsInSlotOffset, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41}, getSlot, originalSlot);
    if (hooks[1].id) hooks[2] = attach(partsInShopSlotOffset, {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83}, getShopSlot, originalShopSlot);
    if (!hooks[2].id) {
        rollbackHooks();
        log("Could not chain all workshop hooks. Page left disabled.");
        return;
    }
    std::wstring languageIni(logPath.data());
    const auto slash = languageIni.find_last_of(L"\\/");
    languageIni.resize(slash == std::wstring::npos ? 0 : slash + 1);
    languageIni += L"MazeSpeedworks.ini";
    const MenuLanguage* lastLanguage = &mazeLanguage(languageIni.c_str());
    setMenuLabels(*lastLanguage);
    bool ready = false;
    for (unsigned attempt = 0; attempt < 4; ++attempt) {
        bool retry = false;
        ready = registerCatalogue(wait, retry);
        if (ready || !retry) break;
        wait(3000);
    }
    if (!ready) {
        rollbackHooks();
        log("Rear-rim catalogue registration failed. Page left disabled.");
        return;
    }
    log("Rear-rim shop hooks installed. Waiting for the Maze Wheels & Tyres menu.");
    while (true) {
        const auto& currentLanguage = mazeLanguage(languageIni.c_str());
        if (&currentLanguage != lastLanguage) {
            setMenuLabels(currentLanguage);
            lastLanguage = &currentLanguage;
        }
        if (visitShopLayouts(true)) log("Four rim menus updated under Performance > Wheels & Tyres.");
        wait(2000);
    }
}

void registerScript() {
    viceHook = GetModuleHandleW(L"ViceHook.dll");
    const auto add = viceHook ? exported<void (*)(HMODULE, void (*)())>("scriptRegister") : nullptr;
    if (add && InterlockedCompareExchange(&registered, 1, 0) == 0) add(module, run);
}
}

extern "C" __declspec(dllexport) void ViceHookOnLoad() { registerScript(); }

BOOL WINAPI DllMain(HMODULE self, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        module = self;
        DisableThreadLibraryCalls(self);
        const auto count = GetModuleFileNameW(self, logPath.data(), static_cast<DWORD>(logPath.size()));
        if (count >= 4 && count < logPath.size() - 1) {
            std::memcpy(logPath.data() + count - 4, L".log", sizeof(L".log"));
        } else logPath[0] = 0;
        registerScript();
    }
    return TRUE;
}
