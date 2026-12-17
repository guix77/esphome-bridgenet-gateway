const status = document.getElementById('status');
const installer = document.getElementById('installer');
const manifestPath = './firmware/bridgenet-aquanext/manifest.json';
try {
  const response = await fetch(manifestPath, {cache: 'no-store'});
  if (!response.ok) throw new Error('No published release');
  const manifest = await response.json();
  if (manifest.builds?.length !== 1 || manifest.builds[0].chipFamily !== 'ESP32-C6' ||
      !manifest.builds[0].parts?.length || !manifest.version) throw new Error('Invalid release');
  status.textContent = `Standard Aquanext · Version ${manifest.version}`;
  installer.setAttribute('manifest', manifestPath);
  installer.hidden = false;
} catch {
  status.textContent = 'USB firmware is not available here yet. Check the project for the package release.';
}
