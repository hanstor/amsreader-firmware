// Run with: node --test ui/test/
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { upgradeWarningText } from '../src/lib/UpgradeHelper.js';

test('the power warning names the board, in the chosen language or in English', () => {
    assert.equal(upgradeWarningText('Pow-U+', 'Kople {0} til straum'), 'Kople Pow-U+ til straum');
    for(const t of [undefined, '']) assert.match(upgradeWarningText('Pow-U+', t), /^WARNING: Pow-U\+ must be connected/);
});
