// Spot price for the price plot, with the price modifiers from the device applied, so it
// compares with the bars. The browser does all of it, and it is only drawn. The prices the
// device calculates with are not involved.
const EIC = {
    '10YNO-1--------2': 'NO1',
    '10YNO-2--------T': 'NO2',
    '10YNO-3--------J': 'NO3',
    '10YNO-4--------9': 'NO4',
    '10Y1001A1001A48H': 'NO5'
};
const PUBLISHED_HOUR = 13; // Tomorrow's prices, Norwegian time

export function spotArea(code) {
    let name = EIC[code] ?? /^(NO[1-5])S$/.exec(code ?? '')?.[1];
    return name ? { name: name } : null;
}

function norwegian(now) {
    let parts = {};
    for(const p of new Intl.DateTimeFormat('en-GB', { timeZone: 'Europe/Oslo', year: 'numeric', month: '2-digit', day: '2-digit', hour: '2-digit', hourCycle: 'h23' }).formatToParts(now)) parts[p.type] = p.value;
    return parts;
}

export function spotDays(now) {
    let p = norwegian(now);
    let days = [`${p.year}-${p.month}-${p.day}`];
    if(Number(p.hour) >= PUBLISHED_HOUR) {
        days.push(new Date(Date.UTC(p.year, p.month - 1, Number(p.day) + 1)).toISOString().slice(0, 10));
    }
    return days;
}

export function spotUrl(area, day) {
    return `https://www.hvakosterstrommen.no/api/v1/prices/${day.slice(0, 4)}/${day.slice(5)}_${area}.json`;
}

// One value per bar, as the average over the time the bar covers. null where there is no price
export function spotForPoints(entries, start, resolution, count) {
    let ms = resolution * 60000;
    let periods = entries
        .filter(e => typeof e.NOK_per_kWh == 'number')
        .map(e => ({ from: Date.parse(e.time_start), to: Date.parse(e.time_end), price: e.NOK_per_kWh }));
    let ret = [];
    for(let i = 0; i < count; i++) {
        let from = start + i * ms;
        let sum = 0, covered = 0;
        for(const p of periods) {
            let overlap = Math.min(p.to, from + ms) - Math.max(p.from, from);
            if(overlap > 0) {
                sum += p.price * overlap;
                covered += overlap;
            }
        }
        ret.push(covered > 0 ? sum / covered : null);
    }
    return ret;
}

// Norwegian electricity support (stromstonad), NOK/kWh without VAT, per year. From section 5 in
// https://lovdata.no/dokument/SF/forskrift/2025-09-08-1791. Add the new year when it is set
const SUPPORT_THRESHOLD = { 2026: 0.77, 2027: 0.79 };
const SUPPORT_SHARE = 0.9;

// The spot price less the support, hour by hour. null for a year without a known threshold
export function withSupport(values, start, resolution) {
    return values.map((value, i) => {
        let threshold = SUPPORT_THRESHOLD[norwegian(start + i * resolution * 60000).year];
        if(value == null || threshold == null) return null;
        return value - Math.max(0, value - threshold) * SUPPORT_SHARE;
    });
}

// The setting: 0 off, 1 spot price and spot price with support, 2 spot price, 3 with support
export function spotLines(mode) {
    return { spot: mode == 1 || mode == 2, support: mode == 1 || mode == 3 };
}

const FIXED = 0, ADD = 1, PCT = 2, SUBTRACT = 3;

// Same rule as PriceService::timeIsInPeriod()
function isInPeriod(rule, time) {
    if(!rule.a.includes(time.weekday) || !rule.h.includes(time.hour)) return false;
    let date = time.month * 100 + time.day;
    let from = (rule.s.m || 1) * 100 + (rule.s.d || 1);
    let to = (rule.e.m || 12) * 100 + (rule.e.d || 31);
    return from <= to ? date >= from && date <= to : date >= from || date <= to;
}

// Applies everything in priceconfig.json but the fixed prices, in the same order as
// PriceService::getPricePoint(). The fixed price is what the spot price stands in for
export function withModifiers(values, start, resolution, rules, direction) {
    return values.map((value, i) => {
        if(value == null) return null;
        let p = norwegian(start + i * resolution * 60000);
        let time = {
            hour: Number(p.hour),
            day: Number(p.day),
            month: Number(p.month),
            weekday: (new Date(Date.UTC(p.year, p.month - 1, p.day)).getUTCDay() + 6) % 7 // Monday is 0
        };
        for(const rule of rules) {
            if(rule.t == FIXED || (rule.d & direction) != direction || !isInPeriod(rule, time)) continue;
            if(rule.t == ADD) value += rule.v;
            else if(rule.t == SUBTRACT) value -= rule.v;
            else if(rule.t == PCT) value += value * rule.v / 100;
        }
        return value;
    });
}

// null when the modifiers are not available. A line without them would be misleading
export async function fetchModifiers() {
    try {
        const response = await fetch('priceconfig.json', { signal: AbortSignal.timeout(10000) });
        return response.ok ? (await response.json()).o : null;
    } catch(e) {
        return null;
    }
}

let cache = {};

export async function fetchSpot(area, now = Date.now()) {
    let urls = spotDays(now).map(day => spotUrl(area, day));
    for(const url in cache) if(!urls.includes(url)) delete cache[url];
    let days = await Promise.all(urls.map(async url => {
        if(cache[url]) return cache[url];
        try {
            const response = await fetch(url, { signal: AbortSignal.timeout(10000), referrerPolicy: 'no-referrer' });
            if(!response.ok) return [];
            return cache[url] = await response.json();
        } catch(e) {
            return []; // Draw the bars without it, and try again at the next refresh
        }
    }));
    return days.flat();
}
