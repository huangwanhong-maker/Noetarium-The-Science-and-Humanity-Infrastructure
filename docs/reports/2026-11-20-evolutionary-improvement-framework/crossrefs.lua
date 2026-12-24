-- Numbered LaTeX equations and semantic references shared by PDF, Word and HTML.
-- After the filter of the kybernesis report (2026-11-19); tables may here have any number of columns.
local latex = FORMAT:match('latex') ~= nil
local refs, counts = {}, {fig = 0, eq = 0, tab = 0}

local function register(id, kind)
  if refs[id] then error('Duplicate label: ' .. id) end
  counts[kind] = counts[kind] + 1
  refs[id] = counts[kind]
end

local function equation(text)
  if not text:match('^\\begin{equation}') then return nil end
  local id = text:match('\\label{([^}]+)}')
  if not id then error('A displayed equation needs a semantic label') end
  local body = text:gsub('^\\begin{equation}%s*', '')
    :gsub('%s*\\end{equation}%s*$', ''):gsub('\\label{[^}]+}', '')
  return id, body
end

local function render_equation(text)
  local id, body = equation(text)
  if not id then return nil end
  if latex then return pandoc.RawBlock('latex', text) end
  return pandoc.Div({pandoc.Para({
    pandoc.Math('DisplayMath', body), pandoc.Space(),
    pandoc.Span({pandoc.Str('(' .. refs[id] .. ')')}, pandoc.Attr('', {'equation-number'}))
  })}, pandoc.Attr(id, {'equation'}))
end

local function caption_prefix(caption, prefix)
  local first = caption.long[1]
  if first and first.content then
    first.content:insert(1, pandoc.Space())
    first.content:insert(1, pandoc.Str(prefix))
  end
end

local function cell_latex(cell)
  return pandoc.write(pandoc.Pandoc(cell.contents), 'latex'):gsub('%s+$', '')
end

-- A table as a float. The first column takes a stated share of the line (the attribute `first` of
-- the enclosing block, or a default by the number of columns); the others share the rest. The
-- attribute `size` gives the type size (small by default, footnotesize for wide tables), and
-- `place` the float placement.
local function table_latex(tbl, id, attrs)
  local n = #tbl.colspecs
  local first = tonumber(attrs and attrs.first) or (n <= 2 and 0.26 or (n == 3 and 0.22 or 0.18))
  local size = (attrs and attrs.size) or 'small'
  local place = (attrs and attrs.place) or '!t'
  local spec = '@{}>{\\raggedright\\arraybackslash}p{' .. string.format('%.2f', first) .. '\\linewidth}'
  for _ = 2, n do spec = spec .. '>{\\raggedright\\arraybackslash}X' end
  spec = spec .. '@{}'
  -- The attribute `widths` states every column: a number is a share of the line, set ragged right;
  -- `c` before a number centres it; `x` takes an equal share of what remains.
  if attrs and attrs.widths then
    spec = '@{}'
    for item in attrs.widths:gmatch('[^,%s]+') do
      if item == 'x' then
        spec = spec .. '>{\\raggedright\\arraybackslash}X'
      elseif item:match('^c') then
        spec = spec .. '>{\\centering\\arraybackslash}p{' .. item:sub(2) .. '\\linewidth}'
      else
        spec = spec .. '>{\\raggedright\\arraybackslash}p{' .. item .. '\\linewidth}'
      end
    end
    spec = spec .. '@{}'
  end
  local caption = pandoc.write(pandoc.Pandoc(tbl.caption.long), 'latex'):gsub('%s+$', '')
  local function row_line(row, bold)
    local cells = {}
    for _, cell in ipairs(row.cells) do
      local text = cell_latex(cell)
      cells[#cells + 1] = (bold and text ~= '') and ('\\textbf{' .. text .. '}') or text
    end
    return table.concat(cells, ' & ') .. ' \\\\'
  end
  local head, body = {}, {}
  for _, row in ipairs(tbl.head.rows) do head[#head + 1] = row_line(row, true) end
  for _, b in ipairs(tbl.bodies) do
    for _, row in ipairs(b.head) do body[#body + 1] = row_line(row, false) end
    for i, row in ipairs(b.body) do
      body[#body + 1] = row_line(row, false)
      if i < #b.body then body[#body + 1] = '\\addlinespace[2.5pt]' end
    end
  end

  -- With the attribute `long`, the table is a longtable that flows with the text and breaks across
  -- pages, its header repeated; X columns become fixed widths that fill the line. The attribute `sep`
  -- gives the gap between columns in points (6 by default).
  if attrs and attrs.long then
    local sep = tonumber(attrs.sep) or 6
    local cols = {}
    if attrs.widths then
      for item in attrs.widths:gmatch('[^,%s]+') do
        if item == 'x' then cols[#cols + 1] = {'raggedright', nil}
        elseif item:match('^c') then cols[#cols + 1] = {'centering', tonumber(item:sub(2))}
        else cols[#cols + 1] = {'raggedright', tonumber(item)} end
      end
    else
      cols[1] = {'raggedright', first}
      for _ = 2, n do cols[#cols + 1] = {'raggedright', nil} end
    end
    local fixed, free = 0, 0
    for _, c in ipairs(cols) do if c[2] then fixed = fixed + c[2] else free = free + 1 end end
    local content = 1 - 2 * sep * (#cols - 1) / 459   -- the text is 162 mm, 459 pt, wide
    local xw = free > 0 and ((content - fixed) / free - 0.002) or 0
    local lspec = '@{}'
    for _, c in ipairs(cols) do
      lspec = lspec .. string.format('>{\\%s\\arraybackslash}p{%.3f\\linewidth}', c[1], c[2] or xw)
    end
    lspec = lspec .. '@{}'
    local headtext = table.concat(head, '\n')
    local out = {'\\begingroup\\' .. size .. string.format('\\setlength{\\tabcolsep}{%dpt}', sep),
      '\\begin{longtable}{' .. lspec .. '}',
      '\\caption{' .. caption .. '}\\label{' .. id .. '}\\\\',
      '\\toprule', headtext, '\\midrule', '\\endfirsthead',
      '\\toprule', headtext, '\\midrule', '\\endhead',
      '\\bottomrule', '\\endlastfoot'}
    for _, line in ipairs(body) do out[#out + 1] = line end
    out[#out + 1] = '\\end{longtable}'
    out[#out + 1] = '\\endgroup'
    return pandoc.RawBlock('latex', table.concat(out, '\n'))
  end

  local out = {'\\begin{table}[' .. place .. ']', '\\centering', '\\' .. size,
    '\\caption{' .. caption .. '}', '\\label{' .. id .. '}',
    '\\begin{tabularx}{\\linewidth}{' .. spec .. '}', '\\toprule'}
  for _, line in ipairs(head) do out[#out + 1] = line end
  out[#out + 1] = '\\midrule'
  for _, line in ipairs(body) do out[#out + 1] = line end
  out[#out + 1] = '\\bottomrule'
  out[#out + 1] = '\\end{tabularx}'
  out[#out + 1] = '\\end{table}'
  return pandoc.RawBlock('latex', table.concat(out, '\n'))
end

function Pandoc(doc)
  if doc.meta.email then
    local name = pandoc.utils.stringify(doc.meta.author)
    local email = pandoc.utils.stringify(doc.meta.email)
    doc.meta.author = pandoc.MetaList({pandoc.MetaInlines({
      pandoc.Str(name), pandoc.LineBreak(),
      pandoc.Link({pandoc.Str(email)}, 'mailto:' .. email)
    })})
  end
  -- Numbered sections, as --number-sections counts them, for references outside LaTeX.
  local level = {0, 0, 0, 0, 0, 0}
  doc:walk({
    Header = function(h)
      if h.classes:includes('unnumbered') then return nil end
      level[h.level] = level[h.level] + 1
      for l = h.level + 1, 6 do level[l] = 0 end
      if h.identifier:match('^sec:') then
        local parts = {}
        for l = 1, h.level do parts[#parts + 1] = tostring(level[l]) end
        if refs[h.identifier] then error('Duplicate label: ' .. h.identifier) end
        refs[h.identifier] = table.concat(parts, '.')
      end
    end
  })
  doc:walk({
    Figure = function(fig) register(fig.identifier, 'fig') end,
    Div = function(div)
      if div.identifier:match('^tab:') then register(div.identifier, 'tab') end
    end,
    RawInline = function(raw)
      local id = equation(raw.text)
      if id then register(id, 'eq') end
    end,
    RawBlock = function(raw)
      local id = equation(raw.text)
      if id then register(id, 'eq') end
    end
  })
  doc = doc:walk({
    Para = function(para)
      if #para.content == 1 and para.content[1].t == 'RawInline' then
        return render_equation(para.content[1].text)
      end
    end,
    RawBlock = function(raw)
      local rendered = render_equation(raw.text)
      if rendered then return rendered end
      if raw.text == '\\clearpage' then
        if FORMAT == 'docx' then
          return pandoc.RawBlock('openxml', '<w:p><w:r><w:br w:type="page"/></w:r></w:p>')
        elseif FORMAT:match('html') then
          return pandoc.RawBlock('html', '<div class="page-break" aria-hidden="true"></div>')
        end
      end
    end,
    RawInline = function(raw)
      local id = raw.text:match('^\\ref{([^}]+)}$')
      if id then
        if not refs[id] then error('Unresolved reference: ' .. id) end
        if latex then return raw end
        return pandoc.Link({pandoc.Str(tostring(refs[id]))}, '#' .. id)
      end
    end,
    Str = function(str)
      -- A tie before a reference: "Figure~", "(Table~", "Sections~", "Appendix~" and the like.
      if str.text:match('%a~$') then
        return pandoc.Str((str.text:gsub('~$', '\u{00a0}')))
      end
    end,
    Figure = function(fig)
      if not latex then caption_prefix(fig.caption, 'Figure ' .. refs[fig.identifier] .. '.') end
      return fig
    end,
    Div = function(div)
      if div.identifier:match('^tab:') then
        local tbl = div.content[1]
        if tbl.t ~= 'Table' then error('Labelled table container needs a table') end
        if latex then return table_latex(tbl, div.identifier, div.attributes) end
        caption_prefix(tbl.caption, 'Table ' .. refs[div.identifier] .. '.')
        return div
      end
    end
  })
  return doc
end
