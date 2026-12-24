-- Numbered LaTeX equations and semantic references shared by PDF, Word and HTML.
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

local function table_latex(tbl, id)
  local out = {'\\begin{table}[!t]', '\\centering', '\\small',
    '\\caption{' .. pandoc.write(pandoc.Pandoc(tbl.caption.long), 'latex'):gsub('%s+$', '') .. '}',
    '\\label{' .. id .. '}',
    '\\begin{tabularx}{\\linewidth}{@{}>{\\raggedright\\arraybackslash}p{0.28\\linewidth}>{\\raggedright\\arraybackslash}p{0.22\\linewidth}>{\\raggedright\\arraybackslash}X@{}}',
    '\\toprule'}
  local function row_text(row, bold)
    local cells = {}
    for _, cell in ipairs(row.cells) do
      local text = cell_latex(cell)
      cells[#cells + 1] = bold and ('\\textbf{' .. text .. '}') or text
    end
    out[#out + 1] = table.concat(cells, ' & ') .. ' \\\\'
  end
  for _, row in ipairs(tbl.head.rows) do row_text(row, true) end
  out[#out + 1] = '\\midrule'
  for _, body in ipairs(tbl.bodies) do
    for _, row in ipairs(body.head) do row_text(row, false) end
    for _, row in ipairs(body.body) do row_text(row, false) end
  end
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
      if str.text == 'Figure~' or str.text == 'Equation~' or str.text == 'Table~' then
        return pandoc.Str(str.text:gsub('~', '\u{00a0}'))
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
        if latex then return table_latex(tbl, div.identifier) end
        caption_prefix(tbl.caption, 'Table ' .. refs[div.identifier] .. '.')
        return div
      end
    end
  })
  return doc
end
