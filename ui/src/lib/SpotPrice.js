// Spot price for the price plot. The browser fetches it directly, and it is only
// drawn. The prices the device calculates with are not involved.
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
    return name ? { name: name, vat: name == 'NO4' ? 1 : 1.25 } : null;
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
export function spotForPoints(entries, start, resolution, count, vat) {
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
        ret.push(covered > 0 ? sum / covered * vat : null);
    }
    return ret;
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
