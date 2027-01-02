// Run with: node --test ui/test/
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { spotArea, spotDays, spotUrl, spotForPoints, fetchSpot } from '../src/lib/SpotPrice.js';

const HOUR = 3600000;
// A day of prices the way hvakosterstrommen.no returns them
function day(start, prices, minutes = 60) {
    let t = Date.parse(start);
    return prices.map((p, i) => ({
        NOK_per_kWh: p,
        time_start: new Date(t + i * minutes * 60000).toISOString(),
        time_end: new Date(t + (i + 1) * minutes * 60000).toISOString()
    }));
}

test('knows the Norwegian price areas, with and without support', () => {
    assert.deepEqual(spotArea('10Y1001A1001A48H'), { name: 'NO5', vat: 1.25 });
    assert.deepEqual(spotArea('NO5S'), { name: 'NO5', vat: 1.25 });
    assert.deepEqual(spotArea('10YNO-1--------2'), { name: 'NO1', vat: 1.25 });
});

test('NO4 has no VAT on power', () => {
    assert.deepEqual(spotArea('10YNO-4--------9'), { name: 'NO4', vat: 1 });
    assert.deepEqual(spotArea('NO4S'), { name: 'NO4', vat: 1 });
});

test('has no spot price for other areas', () => {
    for(const code of ['10Y1001A1001A44P', '', null, undefined, 'NO9S']) assert.equal(spotArea(code), null);
});

test('asks for tomorrow only after the prices are published', () => {
    assert.deepEqual(spotDays(Date.parse('2027-01-02T11:59:00Z')), ['2027-01-02']);
    assert.deepEqual(spotDays(Date.parse('2027-01-02T12:00:00Z')), ['2027-01-02', '2027-01-03']);
});

test('uses the date in Norway, also across year and DST changes', () => {
    assert.deepEqual(spotDays(Date.parse('2026-12-31T23:30:00Z')), ['2027-01-01']);
    assert.deepEqual(spotDays(Date.parse('2026-12-31T20:00:00Z')), ['2026-12-31', '2027-01-01']);
    assert.deepEqual(spotDays(Date.parse('2027-10-30T22:30:00Z')), ['2027-10-31']);
    assert.deepEqual(spotDays(Date.parse('2027-10-31T22:30:00Z')), ['2027-10-31', '2027-11-01']);
});

test('builds the address for a day', () => {
    assert.equal(spotUrl('NO5', '2027-01-02'), 'https://www.hvakosterstrommen.no/api/v1/prices/2027/01-02_NO5.json');
});

test('lines the prices up with the bars and adds VAT', () => {
    const entries = day('2027-01-02T00:00:00+01:00', [1, 2, 3]);
    const start = Date.parse('2027-01-02T01:00:00+01:00');
    assert.deepEqual(spotForPoints(entries, start, 60, 3, 1.25), [2.5, 3.75, null]);
});

test('averages quarters into an hour, and repeats an hour over quarters', () => {
    const start = Date.parse('2027-01-02T00:00:00+01:00');
    assert.deepEqual(spotForPoints(day('2027-01-02T00:00:00+01:00', [1, 2, 3, 4], 15), start, 60, 1, 1), [2.5]);
    assert.deepEqual(spotForPoints(day('2027-01-02T00:00:00+01:00', [1, 2]), start, 15, 5, 1), [1, 1, 1, 1, 2]);
});

test('keeps negative prices and skips broken entries', () => {
    const start = Date.parse('2027-01-02T00:00:00+01:00');
    const entries = day('2027-01-02T00:00:00+01:00', [-0.1, 0.5]);
    entries[1].NOK_per_kWh = null;
    assert.deepEqual(spotForPoints(entries, start, 60, 2, 1), [-0.1, null]);
});

test('gives no prices when the site fails, tries again, and then asks only once', async () => {
    const now = Date.parse('2027-01-02T08:00:00Z');
    const original = globalThis.fetch;
    let calls = 0;
    try {
        globalThis.fetch = async () => { calls++; throw new TypeError('offline'); };
        assert.deepEqual(await fetchSpot('NO5', now), []);
        globalThis.fetch = async () => { calls++; return { ok: false }; };
        assert.deepEqual(await fetchSpot('NO5', now), []);
        globalThis.fetch = async () => { calls++; return { ok: true, json: async () => [1] }; };
        assert.deepEqual(await fetchSpot('NO5', now), [1]);
        assert.deepEqual(await fetchSpot('NO5', now), [1]);
        assert.equal(calls, 3);
    } finally {
        globalThis.fetch = original;
    }
});
