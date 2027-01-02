// Run with: node --test ui/test/
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { parseOwnLanguage, withOwnLanguage, countTexts } from '../src/lib/OwnLanguage.js';

const SERVER = { language: { code: 'nn', name: 'Norsk (nynorsk)' }, btn: { save: 'Lagra' }, conf: { ui: { lang: 'Språk' } } };

test('own texts are added to and replace the ones from the server', () => {
    const own = { language: { code: 'nn' }, btn: { save: 'Lagre' }, conf: { ui: { x: 'Spotpris' } } };
    assert.deepEqual(withOwnLanguage(SERVER, own), {
        language: { code: 'nn', name: 'Norsk (nynorsk)' },
        btn: { save: 'Lagre' },
        conf: { ui: { lang: 'Språk', x: 'Spotpris' } }
    });
    assert.equal(SERVER.btn.save, 'Lagra');
});

test('own texts are only used for their own language', () => {
    assert.deepEqual(withOwnLanguage(SERVER, { language: { code: 'nb' }, btn: { save: 'x' } }), SERVER);
    assert.deepEqual(withOwnLanguage(SERVER, null), SERVER);
});

test('a text never replaces a group, or the other way around', () => {
    assert.deepEqual(withOwnLanguage(SERVER, { language: { code: 'nn' }, btn: 'x', conf: { ui: { lang: { a: 'b' } } } }), SERVER);
});

test('accepts a file with texts, and with a byte order mark', () => {
    const text = '{"language":{"code":"nn"},"btn":{"save":"Lagre"}}';
    assert.deepEqual(parseOwnLanguage(text), { language: { code: 'nn' }, btn: { save: 'Lagre' } });
    assert.deepEqual(parseOwnLanguage('\ufeff' + text), { language: { code: 'nn' }, btn: { save: 'Lagre' } });
});

test('says what is wrong with a file', () => {
    assert.throws(() => parseOwnLanguage('{"a":'), /not valid JSON/);
    for(const t of ['[]', 'null', '"x"', '{"btn":{"save":"x"}}', '{"language":{"code":"nynorsk"}}', '{"language":{"code":7}}'])
        assert.throws(() => parseOwnLanguage(t), /language code/, t);
    assert.throws(() => parseOwnLanguage('{"language":{"code":"nn"},"btn":{"save":3}}'), /btn\.save/);
    assert.throws(() => parseOwnLanguage('{"language":{"code":"nn"},"btn":["x"]}'), /btn/);
    assert.throws(() => parseOwnLanguage('{"language":{"code":"nn"},"a":"' + 'å'.repeat(17000) + '"}'), /32 kB/);
});

test('counts texts without the language information', () => {
    assert.equal(countTexts({ language: { code: 'nn', name: 'x' }, a: 'b', c: { d: 'e', f: { g: 'h' } } }), 3);
});
