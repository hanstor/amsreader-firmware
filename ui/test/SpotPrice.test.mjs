// Run with: node --test ui/test/
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { spotArea, spotDays, spotUrl, spotForPoints, fetchSpot, withModifiers, withSupport, spotLines } from '../src/lib/SpotPrice.js';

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
    assert.deepEqual(spotArea('10Y1001A1001A48H'), { name: 'NO5' });
    assert.deepEqual(spotArea('NO5S'), { name: 'NO5' });
    assert.deepEqual(spotArea('10YNO-1--------2'), { name: 'NO1' });
});

test('knows NO4', () => {
    assert.deepEqual(spotArea('10YNO-4--------9'), { name: 'NO4' });
    assert.deepEqual(spotArea('NO4S'), { name: 'NO4' });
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

test('lines the prices up with the bars', () => {
    const entries = day('2027-01-02T00:00:00+01:00', [1, 2, 3]);
    const start = Date.parse('2027-01-02T01:00:00+01:00');
    assert.deepEqual(spotForPoints(entries, start, 60, 3), [2, 3, null]);
});

test('averages quarters into an hour, and repeats an hour over quarters', () => {
    const start = Date.parse('2027-01-02T00:00:00+01:00');
    assert.deepEqual(spotForPoints(day('2027-01-02T00:00:00+01:00', [1, 2, 3, 4], 15), start, 60, 1), [2.5]);
    assert.deepEqual(spotForPoints(day('2027-01-02T00:00:00+01:00', [1, 2]), start, 15, 5), [1, 1, 1, 1, 2]);
});

test('keeps negative prices and skips broken entries', () => {
    const start = Date.parse('2027-01-02T00:00:00+01:00');
    const entries = day('2027-01-02T00:00:00+01:00', [-0.1, 0.5]);
    entries[1].NOK_per_kWh = null;
    assert.deepEqual(spotForPoints(entries, start, 60, 2), [-0.1, null]);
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

const ALL_DAYS = [0, 1, 2, 3, 4, 5, 6];
const ALL_HOURS = [...Array(24).keys()];
const DAY_HOURS = [8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19];
const FIXED = 0, ADD = 1, PCT = 2, SUBTRACT = 3;
function rule(t, v, extra = {}) {
    return { t, v, d: 1, a: ALL_DAYS, h: ALL_HOURS, s: { m: 0, d: 0 }, e: { m: 0, d: 0 }, ...extra };
}
// Fixed energy price with grid tariff, taxes, a holiday and VAT last
const RULES = [
    rule(FIXED, 0.45),
    rule(ADD, 0.3968, { a: [0, 1, 2, 3, 4], h: DAY_HOURS }),
    rule(ADD, 0.1568, { a: [0, 1, 2, 3, 4], h: ALL_HOURS.filter(h => !DAY_HOURS.includes(h)) }),
    rule(ADD, 0.1568, { a: [5, 6] }),
    rule(ADD, 0.01),
    rule(ADD, 0.0732),
    rule(SUBTRACT, 0.0096),
    rule(SUBTRACT, 0.24, { a: [0, 1, 2, 3, 4], h: DAY_HOURS, s: { m: 3, d: 25 }, e: { m: 3, d: 26 } }),
    rule(PCT, 25)
];
function price(value, time, rules = RULES, direction = 1) {
    return Number(withModifiers([value], Date.parse(time), 60, rules, direction)[0].toFixed(4));
}

test('gives the price the device shows when the energy price is the same', () => {
    assert.equal(price(0.45, '2027-01-02T15:00:00+01:00'), 0.8505); // Saturday
    assert.equal(price(0.45, '2027-01-04T07:00:00+01:00'), 0.8505); // Monday night
    assert.equal(price(0.45, '2027-01-04T08:00:00+01:00'), 1.1505); // Monday day
    assert.equal(price(0.45, '2027-01-04T19:00:00+01:00'), 1.1505);
    assert.equal(price(0.45, '2027-01-04T20:00:00+01:00'), 0.8505);
});

test('replaces the fixed price with the spot price', () => {
    assert.equal(price(1.7125, '2027-01-02T15:00:00+01:00'), 2.4286);
    assert.equal(price(-0.5, '2027-01-02T15:00:00+01:00'), -0.337);
});

test('follows the hour in Norway in summer and the dates of a rule', () => {
    assert.equal(price(0.45, '2027-06-07T06:00:00Z'), 1.1505); // 08:00 in Norway
    assert.equal(price(0.45, '2027-06-07T05:00:00Z'), 0.8505);
    assert.equal(price(0.45, '2027-03-24T12:00:00+01:00'), 1.1505);
    assert.equal(price(0.45, '2027-03-25T12:00:00+01:00'), 0.8505);
    assert.equal(price(0.45, '2027-03-26T12:00:00+01:00'), 0.8505);
});

test('handles a period across new year', () => {
    const rules = [rule(ADD, 1, { s: { m: 11, d: 1 }, e: { m: 3, d: 31 } })];
    assert.equal(price(1, '2027-01-02T12:00:00+01:00', rules), 2);
    assert.equal(price(1, '2027-11-01T00:00:00+01:00', rules), 2);
    assert.equal(price(1, '2027-07-01T12:00:00+02:00', rules), 1);
});

test('uses the rules for the right direction only', () => {
    const rules = [rule(ADD, 1), rule(ADD, 2, { d: 2 }), rule(ADD, 4, { d: 3 })];
    assert.equal(price(0, '2027-01-02T12:00:00+01:00', rules, 1), 5);
    assert.equal(price(0, '2027-01-02T12:00:00+01:00', rules, 2), 6);
});

test('keeps gaps, and moves the hour forward for each point', () => {
    const start = Date.parse('2027-01-04T07:00:00+01:00');
    assert.deepEqual(withModifiers([null, 0.45], start, 60, RULES, 1).map(v => v && Number(v.toFixed(4))), [null, 1.1505]);
});

function supported(value, time) {
    let v = withSupport([value], Date.parse(time), 60)[0];
    return v == null ? v : Number(v.toFixed(4));
}

test('support covers 90 percent of what is above the threshold', () => {
    assert.equal(supported(1.79, '2027-01-02T15:00:00+01:00'), 0.89);
    assert.equal(supported(0.79, '2027-01-02T15:00:00+01:00'), 0.79);
    assert.equal(supported(0.5, '2027-01-02T15:00:00+01:00'), 0.5);
    assert.equal(supported(-0.1, '2027-01-02T15:00:00+01:00'), -0.1);
});

test('uses the threshold for the year in Norway', () => {
    assert.equal(supported(1.77, '2026-12-31T23:00:00+01:00'), 0.87);
    assert.equal(supported(1.79, '2026-12-31T23:00:00Z'), 0.89);
});

test('has no supported price for a year without a known threshold', () => {
    assert.equal(supported(1, '2028-01-01T00:00:00+01:00'), null);
    assert.equal(supported(null, '2027-01-02T15:00:00+01:00'), null);
});

test('support comes before grid tariff and VAT', () => {
    const start = Date.parse('2027-01-02T15:00:00+01:00');
    const v = withModifiers(withSupport([1.79], start, 60), start, 60, RULES, 1)[0];
    assert.equal(Number(v.toFixed(4)), 1.4005); // (0.89 + 0.2304) * 1.25
});

test('the setting picks which lines to draw', () => {
    assert.deepEqual(spotLines(0), { spot: false, support: false });
    assert.deepEqual(spotLines(1), { spot: true, support: true });
    assert.deepEqual(spotLines(2), { spot: true, support: false });
    assert.deepEqual(spotLines(3), { spot: false, support: true });
    for(const mode of [undefined, null, 4, 255]) assert.deepEqual(spotLines(mode), { spot: false, support: false });
});
