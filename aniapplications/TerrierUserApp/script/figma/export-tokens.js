/**
 * @file      script/figma/export-tokens.js
 * @brief     Figma Plugin API script that exports the Terrier UI design tokens as JSON.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 *
 * @details Read-only: it changes nothing in the Figma file. Run it against the
 * "Terrier UI" file (key i9y2mSe81ovnN0QclwNxsG), either through the Figma MCP
 * server's use_figma tool or as a Figma development plugin, and save the returned
 * object as design/tokens/figma-tokens.json. Then run script/generate_tokens.py.
 *
 * Exported collections (all others in the file are older, superseded sets):
 *  - "Theme"               semantic colours, modes Light / Dark (library)
 *  - "Tokens-XRF-Specific" product colours, modes XRF-Light / XRF-Dark (local)
 *  - "Measurements"        spacing/, radius/ and font/ numbers (library)
 *  - "Colors (EvC)"        the primitive palette (local)
 *
 * Library variables cannot be listed without importing them, so the script
 * collects every variable bound to a layer anywhere in the file. A token that
 * no layer uses yet is therefore not exported.
 */

const SEMANTIC_COLLECTIONS = ['Theme', 'Tokens-XRF-Specific'];
const DIMENSION_COLLECTION = 'Measurements';
const DIMENSION_PREFIX = /^(spacing|radius|font)\//;
const PRIMITIVE_COLLECTION = 'Colors (EvC)';

const hex = (c) => {
    const h = (x) => Math.round(x * 255).toString(16).padStart(2, '0');
    return '#' + h(c.r) + h(c.g) + h(c.b) + (c.a !== undefined && c.a < 1 ? h(c.a) : '');
};
const modeKey = (name) => (/dark/i.test(name) ? 'dark' : /light/i.test(name) ? 'light' : 'value');

const collectionCache = new Map();
async function collectionOf(variable) {
    if (!collectionCache.has(variable.variableCollectionId)) {
        let col = null;
        try {
            col = await figma.variables.getVariableCollectionByIdAsync(variable.variableCollectionId);
        } catch (e) { /* library collection not readable */ }
        collectionCache.set(variable.variableCollectionId, col);
    }
    return collectionCache.get(variable.variableCollectionId);
}

/** Resolves a variable for a mode ("light" / "dark" / "value") to { value, ref }. */
async function resolve(variable, mode, depth = 0) {
    const col = await collectionOf(variable);
    const modes = col ? col.modes : Object.keys(variable.valuesByMode).map((id) => ({ modeId: id, name: id }));
    const picked = modes.find((m) => modeKey(m.name) === mode) || modes[0];
    let raw = variable.valuesByMode[picked.modeId];
    if (raw === undefined) raw = Object.values(variable.valuesByMode)[0];
    if (raw && raw.type === 'VARIABLE_ALIAS' && depth < 10) {
        const target = await figma.variables.getVariableByIdAsync(raw.id);
        if (!target) return { value: null, ref: raw.id };
        const r = await resolve(target, mode, depth + 1);
        return { value: r.value, ref: depth === 0 ? target.name : r.ref };
    }
    if (raw && typeof raw === 'object' && 'r' in raw) return { value: hex(raw) };
    return { value: raw };
}

// 1. Every variable bound anywhere in the file.
const ids = new Set();
const addBound = (bv) => {
    if (!bv) return;
    for (const k in bv) {
        const x = bv[k];
        if (Array.isArray(x)) x.forEach((a) => a && a.id && ids.add(a.id));
        else if (x && x.id) ids.add(x.id);
    }
};
const textStyleIds = new Set();
for (const page of figma.root.children) {
    await page.loadAsync();
    page.findAll((n) => {
        try {
            addBound(n.boundVariables);
            for (const key of ['fills', 'strokes']) {
                if (Array.isArray(n[key])) n[key].forEach((p) => addBound(p.boundVariables));
            }
            if (n.type === 'TEXT' && typeof n.textStyleId === 'string' && n.textStyleId) textStyleIds.add(n.textStyleId);
        } catch (e) { /* mixed or unreadable property */ }
        return false;
    });
}

// 2. Local collections are read whole, so unused local tokens are exported too.
for (const col of await figma.variables.getLocalVariableCollectionsAsync()) {
    if (col.name === PRIMITIVE_COLLECTION || SEMANTIC_COLLECTIONS.includes(col.name)) {
        col.variableIds.forEach((id) => ids.add(id));
    }
}

const out = { color: {}, dimension: {}, primitive: {}, typography: {} };
for (const id of ids) {
    const v = await figma.variables.getVariableByIdAsync(id);
    if (!v) continue;
    const col = await collectionOf(v);
    const cname = col ? col.name : '';
    if (SEMANTIC_COLLECTIONS.includes(cname) && v.resolvedType === 'COLOR') {
        const light = await resolve(v, 'light');
        const dark = await resolve(v, 'dark');
        out.color[v.name] = { collection: cname, light, dark };
    } else if (cname === DIMENSION_COLLECTION && v.resolvedType === 'FLOAT' && DIMENSION_PREFIX.test(v.name)) {
        out.dimension[v.name] = (await resolve(v, 'value')).value;
    } else if (cname === PRIMITIVE_COLLECTION && v.resolvedType === 'COLOR') {
        out.primitive[v.name] = (await resolve(v, 'value')).value;
    }
}

// 3. Text styles used by text layers.
for (const sid of textStyleIds) {
    const s = await figma.getStyleByIdAsync(sid);
    if (!s || s.type !== 'TEXT') continue;
    out.typography[s.name] = {
        family: s.fontName.family,
        style: s.fontName.style,
        size: s.fontSize,
        lineHeight: s.lineHeight.unit === 'PIXELS' ? s.lineHeight.value : null,
        letterSpacing: s.letterSpacing.unit === 'PIXELS' ? s.letterSpacing.value : 0,
    };
}

const sortObj = (o) => Object.fromEntries(Object.keys(o).sort().map((k) => [k, o[k]]));
return {
    source: { file: 'Terrier UI', fileKey: figma.fileKey || 'i9y2mSe81ovnN0QclwNxsG', exporter: 'script/figma/export-tokens.js' },
    color: sortObj(out.color),
    dimension: sortObj(out.dimension),
    primitive: sortObj(out.primitive),
    typography: sortObj(out.typography),
};
