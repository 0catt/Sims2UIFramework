Sims2UI = Sims2UI or {}

Sims2UI.DefaultLanguage = 1

Sims2UI.LanguageCodes = {
    [1] = "en", [2] = "en-gb", [3] = "fr", [4] = "de", [5] = "it", [6] = "es", [7] = "nl", [8] = "da", [9] = "sv",
    [10] = "no", [11] = "fi", [12] = "he", [13] = "ru", [14] = "pt", [15] = "ja", [16] = "pl", [17] = "zh-hans",
    [18] = "zh-hant", [19] = "th", [20] = "ko",
}

function Sims2UI.Language()
    if GetSimulatorGlobal and SimulatorGlobal and SimulatorGlobal["Current Language"] then
        local ok, language = pcall(GetSimulatorGlobal, SimulatorGlobal["Current Language"])
        if ok and type(language) == "number" and language > 0 then
            Sims2UI.lastLanguage = language
        end
    end
    return Sims2UI.lastLanguage or Sims2UI.DefaultLanguage
end

function Sims2UI.LanguageCode(language)
    return Sims2UI.LanguageCodes[language or Sims2UI.Language()] or Sims2UI.LanguageCodes[Sims2UI.DefaultLanguage]
end

function Sims2UI.LangFolder(folder)
    return string.gsub(GetUserDirectory(), "\\", "/") .. "/Lua/" .. folder .. "/lang/"
end

function Sims2UI.ReadLangFile(path, texts, problems)
    local file = Sims2UI.OpenFile(path, "rb")
    if not file then
        return false
    end
    local content = file:read("*a")
    file:close()
    local ok, document = pcall(Sims2UI.Xml.parse, content)
    if not ok then
        table.insert(problems, path .. ": " .. tostring(document))
        return false
    end
    local root = nil
    for index = 1, table.getn(document.children) do
        local child = document.children[index]
        if child.tag == "strings" then
            root = child
        end
    end
    if not root then
        table.insert(problems, path .. ": no <strings> element")
        return false
    end
    local entities = Sims2UI.Xml.defaultEntityTable()
    local count = 0
    for index = 1, table.getn(root.children) do
        local entry = root.children[index]
        if entry.tag == "string" then
            local id = entry.attrs.id
            if not id then
                table.insert(problems, path .. ": <string> without an id")
            else
                local parts = {}
                for part = 1, table.getn(entry.children) do
                    local piece = entry.children[part]
                    if piece.text then
                        table.insert(parts, piece.text)
                    elseif piece.tag then
                        table.insert(problems, path .. ": <" .. piece.tag .. "> inside string " .. id .. " was skipped")
                    end
                end
                texts[id] = (Sims2UI.Xml.replaceEntities(table.concat(parts, " "), entities))
                count = count + 1
            end
        end
    end
    if count == 0 then
        table.insert(problems, path .. ": no <string> entries")
    end
    return count > 0
end

function Sims2UI.LoadStrings(folder)
    local strings = { folder = folder, code = Sims2UI.LanguageCode(), texts = {} }
    local problems = {}
    local base = Sims2UI.LanguageCodes[Sims2UI.DefaultLanguage]
    local langFolder = Sims2UI.LangFolder(folder)
    if not Sims2UI.ReadLangFile(langFolder .. base .. ".xml", strings.texts, problems) then
        table.insert(problems, langFolder .. base .. ".xml could not be read")
    end
    if strings.code ~= base then
        local found = Sims2UI.ReadLangFile(langFolder .. strings.code .. ".xml", strings.texts, problems)
        if not found then
            strings.code = base
        end
    end
    return strings, problems
end

function Sims2UI.Text(strings, id, values)
    local text = strings and strings.texts and strings.texts[id] or id
    if values then
        text = string.gsub(text, "{([%w_]+)}", function(name)
            local value = values[name]
            if value ~= nil then
                return tostring(value)
            end
            return "{" .. name .. "}"
        end)
    end
    return text
end
