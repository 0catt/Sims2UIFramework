-- from https://github.com/jonathanpoelen/lua-xmlparser
-- version 2.2.3 (commit 7b05408), changed to run on the game's Lua 5.0 for Sims2UIFramework
--
-- MIT License
--
-- Copyright (c) 2016 Jonathan Poelen
--
-- Permission is hereby granted, free of charge, to any person obtaining a copy
-- of this software and associated documentation files (the "Software"), to deal
-- in the Software without restriction, including without limitation the rights
-- to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
-- copies of the Software, and to permit persons to whom the Software is
-- furnished to do so, subject to the following conditions:
--
-- The above copyright notice and this permission notice shall be included in all
-- copies or substantial portions of the Software.
--
-- THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
-- IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
-- FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
-- AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
-- LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
-- OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
-- SOFTWARE.

Sims2UI = Sims2UI or {}

local io, string, table, pairs = io, string, table, pairs

local slashchar = string.byte('/', 1)
local E = string.byte('E', 1)

--! Return the default entity table.
--! @return table
local function defaultEntityTable()
  return { quot='"', apos='\'', lt='<', gt='>', amp='&', tab='\t', nbsp=' ', }
end

--! @param[in] s string
--! @param[in] entities table : with entity name as key and value as replacement
--! @return string
local function replaceEntities(s, entities)
  return string.gsub(s, '&([^;]+);', function(name)
    local value = entities[name]
    if value then
      return value
    end
    return '&' .. name .. ';'
  end)
end

--! Add entities to resultEntities then return it.
--! Create new table when resultEntities is nul.
--! Create an entity table from the document entity table.
--! @param[in] docEntities table
--! @param[in,out] resultEntities table|nil
--! @return table
local function createEntityTable(docEntities, resultEntities)
  local entities = resultEntities or defaultEntityTable()
  for _,e in pairs(docEntities) do
    e.value = replaceEntities(e.value, entities)
    entities[e.name] = e.value
  end
  return entities
end

--! Return a document `table`.
--! @code
--!   document = {
--!     children = {
--!       { text=string } or
--!       { tag=string,
--!         attrs={ [name]=value ... },
--!         orderedattrs={ { name=string, value=string }, ... },
--!         children={ ... }
--!       },
--!       ...
--!     },
--!     entities = { { name=string, value=string }, ... },
--!     tentities = { name=value, ... } -- only if evalEntities = true
--!   }
--! @endcode
--! If `evalEntities` is `true`, the entities are replaced and
--! a `tentity` member is added to the document `table`.
--! @param[in] s string : xml data
--! @param[in] evalEntities boolean
--! @return table
local function parse(s, evalEntities)
  -- remove comments
  s = string.gsub(s, '<!%-%-(.-)%-%->', '')

  local entities, tentities = {}

  if evalEntities then
    local pos = string.find(s, '<[_%w]')
    if pos then
      string.gsub(string.sub(s, 1, pos), '<!ENTITY%s+([_%w]+)%s+(.)(.-)%2', function(name, _, entity)
        table.insert(entities, {name=name, value=entity})
      end)
      tentities = createEntityTable(entities)
      s = replaceEntities(string.sub(s, pos), tentities)
    end
  end

  local t, l = {}, {}

  local addtext = function(txt)
    local _, _, trimmed = string.find(txt, '^%s*(.*%S)')
    txt = trimmed or ''
    if string.len(txt) ~= 0 then
      table.insert(t, {text=txt})
    end
  end

  string.gsub(s, '<([?!/]?)([-:_%w]+)%s*(/?>?)([^<]*)', function(type, name, closed, txt)
    -- open
    if string.len(type) == 0 then
      local attrs, orderedattrs = {}, {}
      if string.len(closed) == 0 then
        local len = 0
        for all,aname,_,value,starttxt in string.gfind(txt, "(.-([-_%w]+)%s*=%s*(.)(.-)%3%s*(/?>?))") do
          len = len + string.len(all)
          attrs[aname] = value
          table.insert(orderedattrs, {name=aname, value=value})
          if string.len(starttxt) ~= 0 then
            txt = string.sub(txt, len+1)
            closed = starttxt
            break
          end
        end
      end
      table.insert(t, {tag=name, attrs=attrs, children={}, orderedattrs=orderedattrs})

      if string.len(closed) == 0 or string.byte(closed, 1) ~= slashchar then
        table.insert(l, t)
        t = t[table.getn(t)].children
      end

      addtext(txt)
    -- close
    elseif '/' == type then
      t = table.remove(l)

      addtext(txt)
    -- ENTITY
    elseif '!' == type then
      if E == string.byte(name, 1) then
        string.gsub(txt, '([_%w]+)%s+(.)(.-)%2', function(name, _, entity)
          table.insert(entities, {name=name, value=entity})
        end, 1)
      end
    -- elseif '?' == type then
    --   print('?  ' .. name .. ' // ' .. attrs .. '$$')
    -- elseif '-' == type then
    --   print('comment  ' .. name .. ' // ' .. attrs .. '$$')
    -- else
    --   print('o  ' .. #p .. ' // ' .. name .. ' // ' .. attrs .. '$$')
    end
  end)

  return {children=t, entities=entities, tentities=tentities}
end

-- Return a tuple `document table, error file`.
-- @param filename[in] string
-- @param evalEntities[in] boolean : see \c parse()
-- @return table : see parse
local function parseFile(filename, evalEntities)
  local f, err = io.open(filename)
  if f then
    local content = f:read'*a'
    f:close()
    return parse(content, evalEntities), nil
  end
  return f, err
end

Sims2UI.Xml = {
  parse = parse,
  parseFile = parseFile,
  defaultEntityTable = defaultEntityTable,
  replaceEntities = replaceEntities,
  createEntityTable = createEntityTable,
}
