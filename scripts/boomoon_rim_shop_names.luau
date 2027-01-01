-- BooMoonRimShop labels. "pt" and "pt-BR" both select brasileiro for the Luau labels.
local LANGUAGE = "auto"
local FALLBACK_LANGUAGE = "pt"

local TRANSLATIONS = {
    en = {
        rear = "Rear Rims", rearAbout = "Change the style of the rear rims.",
        all = "All Rims", allAbout = "Choose a rim style for the car.",
        rearSize = "Rear Rim Size", rearSizeAbout = "Change the rear rim diameter while keeping the tyre's outer diameter.",
        frontSize = "Front Rim Size", frontSizeAbout = "Change the front rim diameter while keeping the tyre's outer diameter.",
        rim = "Rim", size = "Size", decimal = ".",
    },
    pt = {
        rear = "Aros traseiros", rearAbout = "Altera o estilo dos aros traseiros.",
        all = "Todos os aros", allAbout = "Escolha um estilo de aro para o carro.",
        rearSize = "Tamanho do aro traseiro", rearSizeAbout = "Altera o diâmetro do aro traseiro e mantém o diâmetro externo do pneu.",
        frontSize = "Tamanho do aro dianteiro", frontSizeAbout = "Altera o diâmetro do aro dianteiro e mantém o diâmetro externo do pneu.",
        rim = "Aro", size = "Tamanho", decimal = ",",
    },
    es = {
        rear = "Llantas traseras", rearAbout = "Cambia el estilo de las llantas traseras.",
        all = "Todas las llantas", allAbout = "Elige un estilo de llanta para el coche.",
        rearSize = "Tamaño de la llanta trasera", rearSizeAbout = "Cambia el diámetro de la llanta trasera y conserva el diámetro exterior del neumático.",
        frontSize = "Tamaño de la llanta delantera", frontSizeAbout = "Cambia el diámetro de la llanta delantera y conserva el diámetro exterior del neumático.",
        rim = "Llanta", size = "Tamaño", decimal = ",",
    },
    fr = {
        rear = "Jantes arrière", rearAbout = "Change le style des jantes arrière.",
        all = "Toutes les jantes", allAbout = "Choisissez un style de jante pour la voiture.",
        rearSize = "Taille de la jante arrière", rearSizeAbout = "Modifie le diamètre de la jante arrière en conservant le diamètre extérieur du pneu.",
        frontSize = "Taille de la jante avant", frontSizeAbout = "Modifie le diamètre de la jante avant en conservant le diamètre extérieur du pneu.",
        rim = "Jante", size = "Taille", decimal = ",",
    },
    de = {
        rear = "Hintere Felgen", rearAbout = "Ändert den Stil der hinteren Felgen.",
        all = "Alle Felgen", allAbout = "Wähle einen Felgenstil für das Auto.",
        rearSize = "Hintere Felgengröße", rearSizeAbout = "Ändert den hinteren Felgendurchmesser bei gleichem Reifenaußendurchmesser.",
        frontSize = "Vordere Felgengröße", frontSizeAbout = "Ändert den vorderen Felgendurchmesser bei gleichem Reifenaußendurchmesser.",
        rim = "Felge", size = "Größe", decimal = ",",
    },
    pl = {
        rear = "Tylne felgi", rearAbout = "Zmienia styl tylnych felg.",
        all = "Wszystkie felgi", allAbout = "Wybierz styl felg dla samochodu.",
        rearSize = "Rozmiar tylnej felgi", rearSizeAbout = "Zmienia średnicę tylnej felgi, zachowując zewnętrzną średnicę opony.",
        frontSize = "Rozmiar przedniej felgi", frontSizeAbout = "Zmienia średnicę przedniej felgi, zachowując zewnętrzną średnicę opony.",
        rim = "Felga", size = "Rozmiar", decimal = ",",
    },
}

-- Keep existing hashes so shop and save identifiers remain compatible.
local function hash(name)
    local value = 0
    for index = 1, #name do
        value += string.byte(name, index)
        value = bit32.band(value + bit32.lshift(value, 10), 0xFFFFFFFF)
        value = bit32.bxor(value, bit32.rshift(value, 6))
    end
    value = bit32.band(value + bit32.lshift(value, 3), 0xFFFFFFFF)
    value = bit32.bxor(value, bit32.rshift(value, 11))
    return bit32.band(value + bit32.lshift(value, 15), 0xFFFFFFFF)
end

local function makeLabels(text)
    local labels = {
        [hash("maze_phoenix_rear_rims_page")] = text.rear,
        [hash("maze_phoenix_rear_rims_text")] = text.rearAbout,
        [hash("maze_all_rims_page")] = text.all,
        [hash("maze_all_rims_text")] = text.allAbout,
        [hash("maze_phoenix_rear_rim_sizes_page")] = text.rearSize,
        [hash("maze_phoenix_rear_rim_sizes_text")] = text.rearSizeAbout,
        [hash("maze_front_rim_sizes_page")] = text.frontSize,
        [hash("maze_front_rim_sizes_text")] = text.frontSizeAbout,
        [hash("maze_all_rims_unnamed")] = text.rim,
    }
    for size = 7, 27 do
        local ratio = 50 + (size - 7) * 2
        local title = string.format("%s %02d (0%s%02dx)", text.size, size, text.decimal, ratio)
        labels[hash(string.format("maze_phoenix_rim_size_%02d_name", size))] = title
        labels[hash(string.format("maze_front_rim_size_%02d_name", size))] = title
    end
    return labels
end

-- This label belongs to Maze's localized Weight Reduction item.
local weightLabel = 0xD1203718
local languageWords = {
    en = "weight", pt = "redução", es = "reducci", fr = "poids", de = "gewicht", pl = "redukc",
}
local nameBuffer = buffer.create(256)

local function detectLanguage()
    local selected = string.lower(LANGUAGE)
    if selected == "pt-br" or selected == "pt_br" then return "pt" end
    if TRANSLATIONS[selected] then return selected end
    buffer.fill(nameBuffer, 0, 0)
    local ok, read = pcall(vise.native.call, "VISE::_GET_TEXT_LABEL", "u32,buf,i32->b", weightLabel, nameBuffer, 256)
    if not (ok and read) then return FALLBACK_LANGUAGE end
    local words = string.lower(string.match(buffer.tostring(nameBuffer), "^[^%z]*") or "")
    for code, fragment in languageWords do
        if string.find(words, fragment, 1, true) then return code end
    end
    return FALLBACK_LANGUAGE
end

local ok, ui = pcall(function() return vise.gameui end)
if not (ok and ui and ui.text_override and ui.text_clear) then return end

local applied = {}
local chosen, pending
local wait = 0
vise.on_tick(function()
    wait -= 1
    if wait > 0 then return end
    wait = 180

    local language = detectLanguage()
    if language ~= chosen then
        chosen = language
        pending = makeLabels(TRANSLATIONS[chosen])
    end
    if not pending then return end
    for label, text in pending do
        local fine, done = pcall(ui.text_override, label, text)
        if fine and done then
            applied[label] = true
            pending[label] = nil
        end
    end
    if next(pending) == nil then
        pending = nil
        vise.log("BooMoonRimShop labels active: " .. chosen)
    end
end)

vise.on_unload(function()
    for label in applied do pcall(ui.text_clear, label) end
end)
