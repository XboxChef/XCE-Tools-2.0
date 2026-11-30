# dfm2cpp.py: turns the forms' text .dfm files into C++ loaders for the Win32 port build (win32port/minivcl.h).
#
# Usage: py -I tools/dfm2cpp.py <out dir> <Unit.dfm>...
# For each Unit.dfm it writes <out dir>/<Unit>_dfm.cpp, which defines NewForm<TUnitForm>(): it creates the form and
# its components in .dfm order, sets their properties, links event handlers and component references, then creates
# the windows and fires OnCreate, the way the VCL streams a form in.
import os
import re
import sys

# Components that are not controls: their Left and Top are only where the form designer shows them.
NONVISUAL = {'TMainMenu', 'TPopupMenu', 'TSaveDialog', 'TMenuItem'}
# Form properties that only matter to the designer or to DPI scaling, which the port does not do.
SKIP_FORM = {'OldCreateOrder'}


class Obj:
    def __init__(self, name, cls, depth):
        self.name, self.cls, self.depth = name, cls, depth
        self.props = []  # (name, value)
        self.children = []


def tokens_of_string(text):
    """Parses a Delphi string expression ('abc'#13'def' + ...) into a Python str."""
    out, i = [], 0
    while i < len(text):
        ch = text[i]
        if ch == "'":
            j = i + 1
            while True:
                k = text.index("'", j)
                if k + 1 < len(text) and text[k + 1] == "'":
                    out.append(text[j:k] + "'")
                    j = k + 2
                    continue
                out.append(text[j:k])
                i = k + 1
                break
        elif ch == '#':
            m = re.match(r'#(\$[0-9A-Fa-f]+|\d+)', text[i:])
            v = m.group(1)
            out.append(chr(int(v[1:], 16) if v.startswith('$') else int(v)))
            i += len(m.group(0))
        elif ch in ' +\t':
            i += 1
        else:
            raise ValueError('bad string expression: ' + text)
    return ''.join(out)


def cstr(s):
    """A C++ wide string literal for s."""
    out = []
    for ch in s:
        o = ord(ch)
        if ch == '\\':
            out.append('\\\\')
        elif ch == '"':
            out.append('\\"')
        elif ch == '\r':
            out.append('\\r')
        elif ch == '\n':
            out.append('\\n')
        elif ch == '\t':
            out.append('\\t')
        elif o < 32 or o > 126:
            out.append('\\x%04X""' % o if o <= 0xFFFF else ch)
        else:
            out.append(ch)
    return 'L"' + ''.join(out) + '"'


def parse(path):
    lines = open(path, encoding='latin-1').read().splitlines()
    stack, root, i = [], None, 0
    while i < len(lines):
        line = lines[i].strip()
        i += 1
        if not line:
            continue
        m = re.match(r'(object|inherited|inline)\s+(\w+)\s*:\s*(\w+)$', line)
        if m:
            o = Obj(m.group(2), m.group(3), len(stack))
            if stack:
                stack[-1].children.append(o)
            else:
                root = o
            stack.append(o)
            continue
        if line == 'end':
            stack.pop()
            continue
        m = re.match(r'([\w.]+)\s*=\s*(.*)$', line)
        if not m:
            raise ValueError('%s:%d: cannot parse %r' % (path, i, line))
        name, value = m.group(1), m.group(2)
        if value == '(' or (value.startswith('(') and not value.endswith(')')):
            # A list: one value per line up to the closing ')'.
            items = [value[1:].strip()] if value[1:].strip() else []
            while True:
                part = lines[i].strip()
                i += 1
                if part.endswith(')'):
                    if part[:-1].strip():
                        items.append(part[:-1].strip())
                    break
                items.append(part)
            value = ('list', items)
        elif value.startswith('{'):
            while not lines[i - 1].strip().endswith('}'):
                i += 1
            value = ('binary', None)
        else:
            while value.endswith('+'):
                value = value + ' ' + lines[i].strip()
                i += 1
            value = ('scalar', value)
        stack[-1].props.append((name, value))
    return root


def all_names(o, out):
    out.add(o.name)
    for c in o.children:
        all_names(c, out)
    return out


def scalar(v, names):
    """C++ for a scalar .dfm value, or None when it is a component reference (returned separately)."""
    if v.startswith("'") or v.startswith('#'):
        return cstr(tokens_of_string(v))
    if v.startswith('['):
        parts = [p.strip() for p in v[1:-1].split(',') if p.strip()]
        return '(' + ' | '.join(parts) + ')' if parts else '0'
    if v == 'True':
        return 'true'
    if v == 'False':
        return 'false'
    return v


def emit_props(o, var, names, out, refs, ind, form):
    for name, (kind, v) in o.props:
        if kind == 'binary':
            continue
        if not form and o.cls in NONVISUAL and name in ('Left', 'Top'):
            continue
        if form and name in SKIP_FORM:
            continue
        if name.startswith('On'):
            out.append('%s%s->%s = [f](auto &&...a) { f->%s(a...); };' % (ind, var, name, v))
            continue
        if kind == 'list':
            if name == 'Items.Strings':
                for item in v:
                    out.append('%s%s->Items->Add(%s);' % (ind, var, cstr(tokens_of_string(item))))
            elif name in ('ColWidths', 'RowHeights'):
                for n, item in enumerate(v):
                    out.append('%s%s->%s[%d] = %s;' % (ind, var, name, n, item))
            else:
                raise ValueError('list property %s.%s is not handled' % (o.name, name))
            continue
        if v in names:
            # Components can refer to ones read later, so references are set once all exist.
            refs.append('\tf->%s = f->%s;' % (('' if form else o.name + '->') + name, v) if not form
                        else '\tf->%s = f->%s;' % (name, v))
            continue
        target = name.replace('.', '->', 1) if name.startswith('Font.') else name
        out.append('%s%s->%s = %s;' % (ind, var, target, scalar(v, names)))


def emit_children(o, parent_var, depth, names, out, refs):
    for c in o.children:
        var = 'c%d' % depth
        ind = '\t' * depth
        out.append('%s{' % ind)
        ind2 = '\t' * (depth + 1)
        out.append('%s%s *%s = new %s(f);' % (ind2, c.cls, var, c.cls))
        out.append('%sf->%s = %s;' % (ind2, c.name, var))
        out.append('%s%s->Name = %s;' % (ind2, var, cstr(c.name)))
        emit_props(c, var, names, out, refs, ind2, False)
        out.append('%s%s->SetParentComponent(%s);' % (ind2, var, parent_var))
        emit_children(c, var, depth + 1, names, out, refs)
        out.append('%s}' % ind)


def generate(path, out_dir):
    unit = os.path.splitext(os.path.basename(path))[0]
    root = parse(path)
    names = all_names(root, set()) - {root.name}
    out, refs = [], []
    out.append('// Generated by tools/dfm2cpp.py from %s. Do not edit; edit the .dfm and rebuild.' % os.path.basename(path))
    out.append('#include <vcl.h>')
    out.append('#include "%s.h"' % unit)
    out.append('')
    out.append('template <> TForm *NewForm<%s>(TComponent *Owner, %s **Ref)' % (root.cls, root.cls))
    out.append('{')
    out.append('\t%s *f = new %s(Owner);' % (root.cls, root.cls))
    out.append('\t*Ref = f;')
    out.append('\tf->Name = %s;' % cstr(root.name))
    emit_props(root, 'f', names, out, refs, '\t', True)
    emit_children(root, 'f', 1, names, out, refs)
    out.extend(refs)
    out.append('\tf->CreateHandle();')
    out.append('\tf->LoadedAll();')
    out.append('\tf->DoCreate();')
    out.append('\treturn f;')
    out.append('}')
    os.makedirs(out_dir, exist_ok=True)
    dst = os.path.join(out_dir, unit + '_dfm.cpp')
    text = '\n'.join(out) + '\n'
    if not os.path.exists(dst) or open(dst, encoding='utf-8').read() != text:
        open(dst, 'w', encoding='utf-8', newline='\n').write(text)
    return dst


if __name__ == '__main__':
    for p in sys.argv[2:]:
        print(generate(p, sys.argv[1]))
