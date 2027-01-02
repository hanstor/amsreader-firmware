const WARNING = 'WARNING: {0} must be connected to an external power supply during firmware upgrade. Failure to do so may cause power-down during upload resulting in non-functioning unit.';

export function upgradeWarningText(board, text) {
    return (text || WARNING).replace('{0}', board);
}

export async function upgrade(expected_version) {
    const response = await fetch('upgrade?expected_version='+expected_version, {
        method: 'POST'
    });
    return await response.json();
}
