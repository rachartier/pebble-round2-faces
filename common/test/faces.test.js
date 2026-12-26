const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const assert = require('node:assert');

const ROOT = path.resolve(__dirname, '..', '..');
const FACES = ['horizon', 'billet', 'colonnes'];
const COMMON_LINKS = [
  ['resources/images', 'common/images'],
  ['src/c/common', 'common/c'],
  ['src/pkjs/common', 'common/js'],
];

function readPackage(face) {
  return JSON.parse(fs.readFileSync(path.join(ROOT, face, 'package.json'), 'utf8'));
}

test('every face shares the same messageKeys in the same order', () => {
  const expected = readPackage(FACES[0]).pebble.messageKeys;
  for (const face of FACES.slice(1)) {
    assert.deepStrictEqual(readPackage(face).pebble.messageKeys, expected, `${face} messageKeys drift`);
  }
});

test('every face links to common/ through symbolic links', () => {
  for (const face of FACES) {
    for (const [linkRel, targetRel] of COMMON_LINKS) {
      const linkPath = path.join(ROOT, face, linkRel);
      assert.ok(fs.lstatSync(linkPath).isSymbolicLink(), `${face}/${linkRel} must be a symlink`);
      assert.strictEqual(fs.realpathSync(linkPath), path.join(ROOT, targetRel));
    }
  }
});
