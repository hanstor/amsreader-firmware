// Run with: node --test ui/test/
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { editionName, officialUrl } from '../src/lib/Edition.js';

test('shows the version it is based on, and the name of the edition', () => {
    assert.equal(editionName('v2.6.3-eigen9'), 'v2.6.3 Flotteblomst-edition');
    assert.equal(editionName(undefined), '');
});

test('links to the official release, or to the latest when it is not known', () => {
    const base = 'https://github.com/UtilitechAS/amsreader-firmware/releases/';
    assert.equal(officialUrl('v2.6.2'), base + 'tag/v2.6.2');
    for(const v of [undefined, null, '']) assert.equal(officialUrl(v), base + 'latest');
});
