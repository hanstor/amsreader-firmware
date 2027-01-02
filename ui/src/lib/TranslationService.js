import { writable } from 'svelte/store';
import fetchWithTimeout from './fetchWithTimeout';
import { parseOwnLanguage, withOwnLanguage } from './OwnLanguage.js';

let translations = false;
export const translationsStore = writable(translations);

// The uploaded language file, or null
let ownLanguage;
export const ownLanguageStore = writable(null);

async function getOwnLanguage() {
    try {
        const response = await fetchWithTimeout("translations.json?lang=own");
        ownLanguage = response.ok ? parseOwnLanguage(await response.text()) : null;
    } catch(e) {
        ownLanguage = null;
    }
    ownLanguageStore.set(ownLanguage);
}

export async function getTranslations(lang) {
    const response = await fetchWithTimeout("translations.json" + (lang ? "?lang=" + lang : ""));
    let fromServer = (await response.json())
    if(ownLanguage === undefined) await getOwnLanguage();
    translations = withOwnLanguage(fromServer, ownLanguage);
    translationsStore.set(translations);
};

// Uploads the file, or removes the one on the device when file is null
export async function setOwnLanguage(file) {
    let body;
    if(file) {
        parseOwnLanguage(await file.text());
        body = new FormData();
        body.append("file", file, "own.json");
    }
    const response = await fetch("own-language", { method: "POST", body: body });
    if(!response.ok) throw new Error("The device did not accept it (" + response.status + ")");
    await getOwnLanguage();
    await getTranslations(translations?.language?.code);
}
getTranslations();
