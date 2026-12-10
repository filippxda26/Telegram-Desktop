import { generateKeyPairSync } from 'node:crypto';
import { mkdir, writeFile } from 'node:fs/promises';
import { join } from 'node:path';
import { makeManifest, signRelease } from './manifest.mjs';

const directory = process.argv[2];
await mkdir(directory, { recursive: true });
await writeFile(join(directory, 'portable.zip'), 'test portable package');
await writeFile(join(directory, 'corrupted.zip'), 'test corrupted bytes!');
const keys = generateKeyPairSync('rsa', { modulusLength: 3072 });
const key = keys.privateKey.export({ type: 'pkcs8', format: 'pem' });
await writeFile(join(directory, 'public.der'), keys.publicKey.export({ type: 'spki', format: 'der' }));
const metadata = {
  upstreamVersion: '7.5.2',
  modRevision: 1,
  versionCode: 70050021,
  publishedAt: '2026-12-10T12:00:00Z',
  changelog: 'Test release notes',
  assets: [{ file: 'portable.zip', packageType: 'portable', architecture: 'x64', minSupportedOs: '10.0.0' }],
};
await signRelease(await makeManifest(metadata, directory, 'filippxda26/Telegram-Desktop'), directory, key);
