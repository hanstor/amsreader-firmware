// Own texts, uploaded by the user. They are added to the language file from the server, so the
// file only needs the texts that are missing or should be different, and it is not overwritten
// when the language is downloaded again. Same structure as localazy/source/en.json.

const MAX_SIZE = 32768; // OWN_LANGUAGE_MAX_SIZE in AmsWebServer.cpp

const isGroup = v => v != null && typeof v == 'object' && !Array.isArray(v);

function check(group, path) {
    for(const key of Object.keys(group)) {
        let value = group[key];
        if(isGroup(value)) check(value, path + key + '.');
        else if(typeof value != 'string') throw new Error('"' + path + key + '" is not a text');
    }
}

// Returns the content of the file, or throws an error that tells what is wrong with it
export function parseOwnLanguage(text) {
    if(new TextEncoder().encode(text).length > MAX_SIZE) throw new Error('The file is larger than 32 kB');
    let own;
    try {
        own = JSON.parse(text.replace(/^\ufeff/, ''));
    } catch(e) {
        throw new Error('The file is not valid JSON');
    }
    if(!isGroup(own) || !/^[a-z]{2}$/.test(own.language?.code)) {
        throw new Error('The file has no language code, such as {"language":{"code":"nn"}}');
    }
    check(own, '');
    return own;
}

function merge(base, own) {
    let ret = { ...base };
    for(const key of Object.keys(own)) {
        if(key == '__proto__') continue;
        if(!(key in base)) ret[key] = own[key];
        else if(isGroup(base[key]) && isGroup(own[key])) ret[key] = merge(base[key], own[key]);
        else if(!isGroup(base[key]) && !isGroup(own[key])) ret[key] = own[key];
    }
    return ret;
}

export function withOwnLanguage(translations, own) {
    return own && own.language?.code == translations?.language?.code ? merge(translations, own) : translations;
}

export function countTexts(own) {
    let count = group => Object.values(group).reduce((n, v) => n + (isGroup(v) ? count(v) : 1), 0);
    return count({ ...own, language: {} });
}
