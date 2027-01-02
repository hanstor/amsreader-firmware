// This is an unofficial build. The name and the link to the official release are shown in the
// header, where the official firmware has its upgrade button. That one would replace this build.
export const EDITION = 'Flotteblomst-edition';

const RELEASES = 'https://github.com/UtilitechAS/amsreader-firmware/releases/';

export function editionName(version) {
    return version ? version.split('-')[0] + ' ' + EDITION : '';
}

export function officialUrl(version) {
    return RELEASES + (version ? 'tag/' + version : 'latest');
}
