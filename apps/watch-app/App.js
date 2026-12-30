import AsyncStorage from '@react-native-async-storage/async-storage';
import { StatusBar } from 'expo-status-bar';
import { useCallback, useEffect, useRef, useState } from 'react';
import {
  ActivityIndicator,
  Alert,
  Modal,
  Pressable,
  ScrollView,
  Share,
  StyleSheet,
  Switch,
  Text,
  TextInput,
  View,
} from 'react-native';
import { SafeAreaProvider, SafeAreaView } from 'react-native-safe-area-context';
import { call, guessMac } from './api';
import {
  BellIcon,
  BluetoothIcon,
  BoltIcon,
  CameraIcon,
  CheckIcon,
  ChevronRight,
  GalleryIcon,
  LayersIcon,
  MoonIcon,
  RefreshIcon,
  SendIcon,
  ShareIcon,
  SlidersIcon,
  SpeakerIcon,
  SunIcon,
  WatchIcon,
  WifiIcon,
} from './Icons';
import { C, screens } from './theme';
import Watch from './Watch';

const SPOT_NAMES = ['Top Left', 'Top Middle', 'Top Right', 'Under the Eyes'];
const TEXT_SIZES = ['Small', 'Med', 'Large'];

function IconBadge({ color, children }) {
  return (
    <View style={[s.badge, { backgroundColor: color }]}>
      {children}
    </View>
  );
}

function SectionHeader({ title, right, onRight }) {
  return (
    <View style={s.sectionHead}>
      <Text style={s.sectionTitle}>{title}</Text>
      {!!right && (
        <Pressable onPress={onRight} accessibilityRole="button" accessibilityLabel={right} hitSlop={8}>
          <Text style={s.sectionAction}>{right}</Text>
        </Pressable>
      )}
    </View>
  );
}

function InsetCard({ children, style }) {
  return <View style={[s.card, style]}>{children}</View>;
}

function SettingRow({ icon, iconBg, title, value, subtitle, onPress, right, isLast, disabled }) {
  const content = (
    <View style={[s.row, disabled && { opacity: 0.45 }]}>
      {!!icon && <IconBadge color={iconBg}>{icon}</IconBadge>}
      <View style={s.rowBody}>
        <Text style={s.rowTitle} numberOfLines={1}>{title}</Text>
        {!!subtitle && <Text style={s.rowSub} numberOfLines={1}>{subtitle}</Text>}
      </View>
      {!!value && <Text style={s.rowValue} numberOfLines={1}>{value}</Text>}
      {right !== undefined ? right : onPress ? <ChevronRight color={C.gray} size={16} /> : null}
    </View>
  );
  return (
    <View>
      {onPress ? (
        <Pressable
          onPress={onPress}
          disabled={disabled}
          accessibilityRole="button"
          accessibilityLabel={value ? `${title}, ${value}` : title}
          style={({ pressed }) => [pressed && { backgroundColor: '#262629' }]}
        >
          {content}
        </Pressable>
      ) : content}
      {!isLast && <View style={[s.sep, icon ? { marginLeft: 56 } : { marginLeft: 16 }]} />}
    </View>
  );
}

// Smooth touch-draggable iOS-style Brightness slider (10% - 100%, zero extra native deps).
function BrightnessSlider({ value, onChange, disabled }) {
  const widthRef = useRef(220);
  const pct = Math.max(10, Math.min(100, value ?? 100));
  const ratio = (pct - 10) / 90;

  const updateFromX = (x) => {
    if (disabled) return;
    const w = Math.max(1, widthRef.current);
    const raw = 10 + (Math.max(0, Math.min(w, x)) / w) * 90;
    const snapped = Math.max(10, Math.min(100, Math.round(raw / 5) * 5));
    if (snapped !== pct) onChange(snapped);
  };

  return (
    <View style={[s.sliderWrap, disabled && { opacity: 0.45 }]}>
      <Pressable
        accessibilityRole="button"
        accessibilityLabel="Decrease brightness"
        disabled={disabled}
        onPress={() => onChange(Math.max(10, pct - 10))}
        hitSlop={10}
      >
        <SunIcon color={C.muted} size={16} />
      </Pressable>
      <View
        style={s.sliderTrackOuter}
        onLayout={(e) => { widthRef.current = e.nativeEvent.layout.width; }}
        onStartShouldSetResponder={() => !disabled}
        onMoveShouldSetResponder={() => !disabled}
        onResponderGrant={(e) => updateFromX(e.nativeEvent.locationX)}
        onResponderMove={(e) => updateFromX(e.nativeEvent.locationX)}
        accessibilityRole="adjustable"
        accessibilityLabel={`Brightness ${pct}%`}
      >
        <View style={s.sliderTrack}>
          <View style={[s.sliderFill, { width: `${Math.round(ratio * 100)}%` }]} />
        </View>
        <View style={[s.sliderThumb, { left: `${Math.round(ratio * 100)}%` }]} />
      </View>
      <Pressable
        accessibilityRole="button"
        accessibilityLabel="Increase brightness"
        disabled={disabled}
        onPress={() => onChange(Math.min(100, pct + 10))}
        hitSlop={10}
      >
        <SunIcon color={C.ink} size={20} />
      </Pressable>
    </View>
  );
}

function TextSizeSegmented({ value = 1, onChange, disabled }) {
  return (
    <View style={[s.segWrap, disabled && { opacity: 0.45 }]}>
      {TEXT_SIZES.map((label, idx) => {
        const active = value === idx;
        return (
          <Pressable
            key={label}
            disabled={disabled}
            onPress={() => onChange(idx)}
            accessibilityRole="button"
            accessibilityLabel={`Text size ${label}`}
            accessibilityState={{ selected: active }}
            style={[s.segBtn, active && s.segBtnActive]}
          >
            <Text style={[s.segText, active && s.segTextActive, { fontSize: idx === 0 ? 13 : idx === 1 ? 15 : 17 }]}>
              {label}
            </Text>
          </Pressable>
        );
      })}
    </View>
  );
}

function Sheet({ visible, title, onClose, rightLabel, onRight, children }) {
  return (
    <Modal visible={visible} animationType="slide" presentationStyle="pageSheet" onRequestClose={onClose}>
      <SafeAreaView style={s.sheetBg} edges={['top', 'bottom']}>
        <View style={s.sheetHeader}>
          <Pressable onPress={onClose} accessibilityRole="button" accessibilityLabel="Close" hitSlop={10} style={s.sheetSide}>
            <Text style={s.sheetAction}>Done</Text>
          </Pressable>
          <Text style={s.sheetTitle} numberOfLines={1}>{title}</Text>
          <View style={[s.sheetSide, { alignItems: 'flex-end' }]}>
            {!!rightLabel && (
              <Pressable onPress={onRight} accessibilityRole="button" accessibilityLabel={rightLabel} hitSlop={10}>
                <Text style={s.sheetAction}>{rightLabel}</Text>
              </Pressable>
            )}
          </View>
        </View>
        <ScrollView style={{ flex: 1 }} contentContainerStyle={s.sheetBody} keyboardShouldPersistTaps="handled">
          {children}
        </ScrollView>
      </SafeAreaView>
    </Modal>
  );
}

// Apple Watch-style Pairing Screen
function Connect({ mac, setMac, onPaired }) {
  const [code, setCode] = useState('');
  const [asked, setAsked] = useState(false);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState('');
  const [showMac, setShowMac] = useState(!mac);

  const run = async (work) => {
    setBusy(true);
    setError('');
    try { await work(); } catch (e) { setError(e.message); }
    setBusy(false);
  };
  const ask = () => run(async () => {
    await call(mac.trim(), '/pair/start', { body: {} });
    setAsked(true);
  });
  const pair = () => run(async () => {
    const res = await call(mac.trim(), '/pair', { body: { code } });
    onPaired(res.token);
  });

  const digits = code.replace(/\D/g, '').slice(0, 6);

  return (
    <ScrollView contentContainerStyle={s.pairWrap} keyboardShouldPersistTaps="handled">
      <View style={{ marginBottom: 24 }}>
        <Watch size={120} />
      </View>
      <Text style={s.pairTitle}>Pair Your Watch</Text>
      <Text style={s.pairSub}>Keep your iPhone and Mac on the same Wi-Fi network.</Text>

      <Pressable
        onPress={ask}
        disabled={busy || !mac.trim()}
        accessibilityRole="button"
        accessibilityLabel={asked ? 'Show a new pairing code' : 'Show pairing code on watch'}
        style={({ pressed }) => [s.primaryBtn, (busy || !mac.trim()) && s.disabledBtn, pressed && { opacity: 0.75 }]}
      >
        <Text style={s.primaryBtnText}>{asked ? 'Show a New Code' : 'Start Pairing'}</Text>
      </Pressable>

      {asked && (
        <View style={s.pairCodeCard}>
          <Text style={s.pairLabel}>Enter the 6-digit code shown on your watch</Text>
          <View style={s.codeBoxes}>
            {[0, 1, 2, 3, 4, 5].map((i) => (
              <View key={i} style={[s.codeBox, digits.length === i && { borderColor: C.hi }]}>
                <Text style={s.codeDigit}>{digits[i] || ''}</Text>
              </View>
            ))}
          </View>
          <TextInput
            accessibilityLabel="6-digit pairing code"
            style={s.codeInput}
            value={code}
            onChangeText={setCode}
            keyboardType="number-pad"
            maxLength={6}
            placeholder="000000"
            placeholderTextColor={C.muted}
          />
          <Pressable
            onPress={pair}
            disabled={busy || digits.length !== 6}
            accessibilityRole="button"
            accessibilityLabel="Connect watch"
            style={({ pressed }) => [s.primaryBtn, (busy || digits.length !== 6) && s.disabledBtn, pressed && { opacity: 0.75 }]}
          >
            <Text style={s.primaryBtnText}>{busy ? 'Connecting...' : 'Connect Watch'}</Text>
          </Pressable>
        </View>
      )}

      {!!error && <Text accessibilityLiveRegion="polite" style={s.errorText}>{error}</Text>}

      <Pressable onPress={() => setShowMac((v) => !v)} style={{ marginTop: 22, padding: 8 }}>
        <Text style={s.linkText}>{showMac ? 'Hide Mac address' : `Change Mac address (${mac || 'not set'})`}</Text>
      </Pressable>
      {showMac && (
        <TextInput
          accessibilityLabel="Mac address"
          style={s.macInput}
          value={mac}
          onChangeText={setMac}
          autoCapitalize="none"
          autoCorrect={false}
          placeholder="Mac hostname or IP address"
          placeholderTextColor={C.muted}
        />
      )}
    </ScrollView>
  );
}

function Main() {
  const [saved, setSaved] = useState(null);
  const [live, setLive] = useState(null);
  const [offline, setOffline] = useState('');
  const [tab, setTab] = useState('watch'); // 'watch' | 'gallery' | 'actions'
  const [syncState, setSyncState] = useState('idle'); // 'idle' | 'syncing' | 'synced' | 'error'
  const [toast, setToast] = useState('');
  const [busy, setBusy] = useState(false);

  // Modals / Sheets
  const [sheet, setSheet] = useState(null); // 'display' | 'sounds' | 'screens' | 'wifi' | 'reset' | 'customize' | 'note' | 'connection'
  const [customDraft, setCustomDraft] = useState(null);
  const [customSpot, setCustomSpot] = useState(1);

  // Screenshot state
  const [shot, setShot] = useState(null); // { image, at }
  const [shotBusy, setShotBusy] = useState(false);
  const [shotError, setShotError] = useState('');
  const [simPreview, setSimPreview] = useState(false);

  // Quick Note & Wi-Fi inputs
  const [noteText, setNoteText] = useState('');
  const [ssid, setSsid] = useState('');
  const [wifiPass, setWifiPass] = useState('');

  const debounceRef = useRef(null);

  useEffect(() => {
    (async () => {
      let old = {};
      try { old = JSON.parse(await AsyncStorage.getItem('watch-link')) ?? {}; } catch {}
      setSaved({ mac: old.mac || (await guessMac()), token: old.token ?? '', draft: old.draft ?? null });
    })();
  }, []);

  useEffect(() => {
    if (saved) AsyncStorage.setItem('watch-link', JSON.stringify(saved)).catch(() => {});
  }, [saved]);

  useEffect(() => {
    if (!toast) return;
    const t = setTimeout(() => setToast(''), 3000);
    return () => clearTimeout(t);
  }, [toast]);

  const mac = saved?.mac?.trim() || '';
  const token = saved?.token || '';

  const refresh = useCallback(async () => {
    if (!mac || !token) return;
    try {
      const data = await call(mac, '/state', { token });
      setLive(data);
      setOffline('');
    } catch (e) {
      if (e.status === 401) setSaved((s) => ({ ...s, token: '' }));
      else setOffline(e.message);
    }
  }, [mac, token]);

  useEffect(() => {
    if (!token) return;
    const first = setTimeout(refresh, 0);
    const again = setInterval(refresh, 6000);
    return () => { clearTimeout(first); clearInterval(again); };
  }, [token, refresh]);

  // Debounced auto-sync for instant toggles, sliders, and quick theme taps
  const pushChoice = useCallback((nextChoice, immediate = false) => {
    setSaved((prev) => ({ ...prev, draft: nextChoice }));
    if (debounceRef.current) clearTimeout(debounceRef.current);
    const runSync = async () => {
      setSyncState('syncing');
      try {
        const res = await call(mac, '/look', { token, body: nextChoice });
        await refresh();
        setSaved((prev) => ({ ...prev, draft: null }));
        setSyncState('synced');
        if (!res.sent) setToast('Saved on Mac. Syncs when watch reconnects.');
        setTimeout(() => setSyncState((cur) => (cur === 'synced' ? 'idle' : cur)), 2000);
      } catch (e) {
        setSyncState('error');
        setToast(e.message);
      }
    };
    if (immediate) runSync();
    else debounceRef.current = setTimeout(runSync, 250);
  }, [mac, token, refresh]);

  if (!saved) return <SafeAreaView style={s.screen} />;

  if (!token) {
    return (
      <SafeAreaView style={s.screen} edges={['top', 'bottom']}>
        <StatusBar style="light" />
        <Connect
          mac={saved.mac}
          setMac={(value) => setSaved((prev) => ({ ...prev, mac: value }))}
          onPaired={(key) => { setLive(null); setSaved((prev) => ({ ...prev, token: key, draft: null })); }}
        />
      </SafeAreaView>
    );
  }

  if (!live) {
    return (
      <SafeAreaView style={[s.screen, s.centerScreen]} edges={['top', 'bottom']}>
        <StatusBar style="light" />
        <Watch size={108} />
        <Text style={s.loadingTitle}>{offline ? 'Watch Offline' : 'Connecting to Watch...'}</Text>
        <Text style={s.loadingSub}>{offline || 'Checking Wi-Fi and Mac bridge'}</Text>
        {!!offline && (
          <View style={{ flexDirection: 'row', gap: 12, marginTop: 20 }}>
            <Pressable onPress={refresh} style={s.secondaryPill}>
              <Text style={s.secondaryPillText}>Retry</Text>
            </Pressable>
            <Pressable onPress={() => setSaved((prev) => ({ ...prev, token: '' }))} style={s.secondaryPill}>
              <Text style={[s.secondaryPillText, { color: C.hi }]}>Pair Again</Text>
            </Pressable>
          </View>
        )}
      </SafeAreaView>
    );
  }

  const { catalog, watch } = live;
  const choice = { text_sz: 1, ...(saved.draft ?? live.choice) };
  const isOnline = !offline && watch.connected;
  const canSync = !offline && watch.ready;
  const canShot = !!live.capabilities?.screenshot;

  const updateQuick = (patch, immediate = false) => {
    pushChoice({ ...choice, ...patch }, immediate);
  };

  const captureScreenshot = async () => {
    if (!isOnline) {
      setShotError('Watch is offline. Check Wi-Fi and Mac bridge.');
      return;
    }
    setShotBusy(true);
    setShotError('');
    setSimPreview(false);
    try {
      const res = await call(mac, '/screenshot', { token, body: {}, timeoutMs: 16000 });
      setShot({ image: res.image, at: res.at || Date.now() });
    } catch (e) {
      setShotError(e.status === 404 ? 'Screenshot endpoint not enabled on bridge yet.' : e.message);
    }
    setShotBusy(false);
  };

  const pingWatch = async () => {
    if (!isOnline) { setToast('Watch is offline.'); return; }
    setBusy(true);
    try {
      await call(mac, '/ping', { token, body: {} });
      setToast('Pinged your watch.');
    } catch (e) {
      setToast(e.message);
    }
    setBusy(false);
  };

  const sendNote = async () => {
    const clean = noteText.trim();
    if (!clean) return;
    setBusy(true);
    try {
      await call(mac, '/notify', { token, body: { text: clean } });
      setNoteText('');
      setSheet(null);
      setToast('Note sent to watch.');
    } catch (e) {
      setToast(e.message);
    }
    setBusy(false);
  };

  const netAction = async (path, body, done) => {
    setBusy(true);
    try {
      await call(mac, path, { token, body });
      await refresh();
      setToast(done);
    } catch (e) {
      setToast(e.message);
    }
    setBusy(false);
  };

  const openCustomize = (seed) => {
    setCustomDraft({ ...choice, ...(seed || {}) });
    setCustomSpot(1);
    setSheet('customize');
  };

  const applyCustomize = () => {
    if (!customDraft) return;
    pushChoice(customDraft, true);
    setSheet(null);
  };

  const order = [...choice.screens, ...Object.keys(screens).filter((k) => !choice.screens.includes(k))];
  const toggleScreen = (k) => {
    const on = choice.screens.includes(k);
    updateQuick({ screens: on ? choice.screens.filter((x) => x !== k) : [...choice.screens, k] }, true);
  };
  const moveScreen = (i, d) => {
    const list = [...choice.screens];
    [list[i], list[i + d]] = [list[i + d], list[i]];
    updateQuick({ screens: list }, true);
  };

  const statusPill = () => {
    if (offline) return { dot: C.bad, text: 'Offline' };
    if (syncState === 'syncing') return { dot: C.hi, text: 'Syncing...' };
    if (syncState === 'synced') return { dot: C.ok, text: 'Synced' };
    if (!watch.connected) return { dot: C.bad, text: 'Disconnected' };
    return { dot: C.ok, text: `Connected · ${watch.battery ?? '?'}%` };
  };
  const pill = statusPill();

  const batteryPct = Math.max(0, Math.min(100, watch.battery ?? 0));
  const batteryColor = batteryPct <= 20 ? C.bad : batteryPct <= 40 ? C.warn : C.ok;

  const activeTheme = catalog.themes.find((t) => t.id === choice.theme) ?? catalog.themes[0];
  const classicThemes = catalog.themes.slice(0, Math.ceil(catalog.themes.length / 2));
  const altThemes = catalog.themes.slice(Math.ceil(catalog.themes.length / 2));

  const formatShotTime = (ms) => {
    if (!ms) return '';
    const diff = Math.max(0, Math.round((Date.now() - ms) / 1000));
    if (diff < 10) return 'Captured just now';
    if (diff < 60) return `Captured ${diff}s ago`;
    return `Captured ${Math.round(diff / 60)}m ago`;
  };

  return (
    <SafeAreaView style={s.screen} edges={['top', 'bottom']}>
      <StatusBar style="light" />

      {/* Top Large Header + Non-Blocking Status Pill */}
      <View style={s.header}>
        <Text style={s.largeTitle}>
          {tab === 'watch' ? 'My Watch' : tab === 'gallery' ? 'Face Gallery' : 'Actions'}
        </Text>
        <Pressable
          onPress={() => setSheet('connection')}
          accessibilityRole="button"
          accessibilityLabel={`Watch status: ${pill.text}`}
          style={({ pressed }) => [s.statusPill, pressed && { opacity: 0.7 }]}
        >
          <View style={[s.statusDot, { backgroundColor: pill.dot }]} />
          <Text style={s.statusText}>{pill.text}</Text>
        </Pressable>
      </View>

      {!!toast && (
        <View accessibilityLiveRegion="polite" style={s.toast}>
          <Text style={s.toastText}>{toast}</Text>
        </View>
      )}

      {/* TAB 1: MY WATCH */}
      {tab === 'watch' && (
        <ScrollView style={{ flex: 1 }} contentContainerStyle={s.scrollContent}>
          {/* Hero Watch Preview Card */}
          <View style={[s.heroCard, !isOnline && { opacity: 0.7 }]}>
            <Pressable onPress={() => openCustomize()} accessibilityRole="button" accessibilityLabel="Customize active watch face">
              <Watch choice={choice} catalog={catalog} facts={live.preview} battery={watch.battery} size={112} />
            </Pressable>
            <View style={s.heroInfo}>
              <Text style={s.heroName}>Iris Watch</Text>
              <Text style={s.heroMeta}>
                {isOnline ? `${watch.wifi ? `Wi-Fi · ${watch.wifi}` : 'Mac Bridge'}${watch.bt ? ' · BT On' : ''}` : 'Check Wi-Fi & Mac bridge'}
              </Text>
              <View style={s.batRow}>
                <View style={s.batTrack}>
                  <View style={[s.batFill, { width: `${batteryPct}%`, backgroundColor: batteryColor }]} />
                </View>
                <Text style={[s.batLabel, { color: batteryColor }]}>{watch.battery ?? '--'}%</Text>
              </View>
              <View style={s.heroPills}>
                <Pressable
                  onPress={() => { setTab('actions'); captureScreenshot(); }}
                  disabled={!isOnline}
                  accessibilityRole="button"
                  accessibilityLabel="Capture watch screenshot"
                  style={({ pressed }) => [s.heroBtn, !isOnline && s.disabledBtn, pressed && { opacity: 0.7 }]}
                >
                  <CameraIcon color={C.ink} size={14} />
                  <Text style={s.heroBtnText}>Screenshot</Text>
                </Pressable>
                <Pressable
                  onPress={pingWatch}
                  disabled={!isOnline || busy}
                  accessibilityRole="button"
                  accessibilityLabel="Ping watch"
                  style={({ pressed }) => [s.heroBtn, !isOnline && s.disabledBtn, pressed && { opacity: 0.7 }]}
                >
                  <BellIcon color={C.hi} size={14} />
                  <Text style={[s.heroBtnText, { color: C.hi }]}>Ping</Text>
                </Pressable>
              </View>
            </View>
          </View>

          {/* My Faces Horizontal Strip */}
          <SectionHeader title="MY FACES" right="Edit" onRight={() => openCustomize()} />
          <ScrollView
            horizontal
            showsHorizontalScrollIndicator={false}
            snapToInterval={110}
            decelerationRate="fast"
            contentContainerStyle={s.facesStrip}
          >
            {catalog.themes.map((t) => {
              const active = choice.theme === t.id;
              return (
                <Pressable
                  key={t.id}
                  onPress={() => (active ? openCustomize() : updateQuick({ theme: t.id }, true))}
                  accessibilityRole="button"
                  accessibilityLabel={`${t.name} face${active ? ', Active' : ''}`}
                  accessibilityState={{ selected: active }}
                  style={({ pressed }) => [s.miniFaceCard, active && s.miniFaceActive, pressed && { opacity: 0.8 }]}
                >
                  <Watch choice={{ ...choice, theme: t.id }} catalog={catalog} facts={live.preview} battery={watch.battery} size={68} />
                  <Text style={s.miniFaceName} numberOfLines={1}>{t.name}</Text>
                  <Text style={[s.miniFaceTag, active && { color: C.hi }]}>{active ? 'Active' : 'Apply'}</Text>
                </Pressable>
              );
            })}
          </ScrollView>

          {/* Group A: Display & Feel */}
          <SectionHeader title="DISPLAY & FEEL" />
          <InsetCard>
            <SettingRow
              icon={<SunIcon color="#FFF" size={16} />}
              iconBg={C.hi}
              title="Display & Brightness"
              value={`${choice.bright}% · ${TEXT_SIZES[choice.text_sz ?? 1]}`}
              onPress={() => setSheet('display')}
            />
            <SettingRow
              icon={<SpeakerIcon color="#FFF" size={16} />}
              iconBg={C.pink}
              title="Sounds & Haptics"
              value={choice.sound ? 'On' : 'Off'}
              onPress={() => setSheet('sounds')}
            />
            <SettingRow
              icon={<LayersIcon color="#FFF" size={16} />}
              iconBg={C.indigo}
              title="Screens & Order"
              value={`${choice.screens.length} active`}
              onPress={() => setSheet('screens')}
              isLast
            />
          </InsetCard>

          {/* Group B: Connectivity & System */}
          <SectionHeader title="CONNECTIVITY & SYSTEM" />
          <InsetCard>
            <SettingRow
              icon={<WifiIcon color="#FFF" size={16} />}
              iconBg={C.blue}
              title="Wi-Fi"
              value={live.net?.active || watch.wifi || 'Not connected'}
              onPress={() => setSheet('wifi')}
            />
            <SettingRow
              icon={<BluetoothIcon color="#FFF" size={16} />}
              iconBg={C.blue}
              title="Bluetooth"
              subtitle={live.net?.bt_conn ? 'Phone connected over BLE' : live.net?.bt ? 'OpenBot-Watch' : 'Off'}
              right={
                <Switch
                  accessibilityLabel="Watch Bluetooth"
                  value={!!(live.net ? live.net.bt : watch.bt)}
                  disabled={busy || !live.net}
                  onValueChange={(on) => netAction('/bt', { on }, on ? 'Bluetooth on.' : 'Bluetooth off.')}
                  trackColor={{ true: C.ok, false: C.elevated }}
                />
              }
            />
            <SettingRow
              icon={<SlidersIcon color="#FFF" size={16} />}
              iconBg={C.gray}
              title="Reset & Pairing"
              onPress={() => setSheet('reset')}
              isLast
            />
          </InsetCard>

          {live.problems?.length > 0 && (
            <View style={s.warnBox}>
              {live.problems.map((p) => <Text key={p} style={s.warnText}>{p}</Text>)}
            </View>
          )}
        </ScrollView>
      )}

      {/* TAB 2: FACE GALLERY */}
      {tab === 'gallery' && (
        <ScrollView style={{ flex: 1 }} contentContainerStyle={s.scrollContent}>
          <SectionHeader title="IRIS CLASSICS" right="Customize" onRight={() => openCustomize()} />
          <ScrollView horizontal showsHorizontalScrollIndicator={false} contentContainerStyle={s.galleryRow}>
            {classicThemes.map((t) => {
              const active = choice.theme === t.id;
              return (
                <Pressable
                  key={t.id}
                  onPress={() => openCustomize({ theme: t.id })}
                  style={s.galleryCard}
                >
                  <Watch choice={{ ...choice, theme: t.id }} catalog={catalog} facts={live.preview} battery={watch.battery} size={108} />
                  <Text style={s.galleryName} numberOfLines={1}>{t.name}</Text>
                  <Pressable
                    onPress={() => updateQuick({ theme: t.id }, true)}
                    accessibilityRole="button"
                    accessibilityLabel={active ? `${t.name} active` : `Apply ${t.name}`}
                    style={[s.galleryPill, active && s.galleryPillActive]}
                  >
                    <Text style={[s.galleryPillText, active && { color: C.hi }]}>{active ? 'Active ✓' : 'Apply'}</Text>
                  </Pressable>
                </Pressable>
              );
            })}
          </ScrollView>

          {altThemes.length > 0 && (
            <>
              <SectionHeader title="NIGHT & CONTRAST" />
              <ScrollView horizontal showsHorizontalScrollIndicator={false} contentContainerStyle={s.galleryRow}>
                {altThemes.map((t) => {
                  const active = choice.theme === t.id;
                  return (
                    <Pressable
                      key={t.id}
                      onPress={() => openCustomize({ theme: t.id })}
                      style={s.galleryCard}
                    >
                      <Watch choice={{ ...choice, theme: t.id }} catalog={catalog} facts={live.preview} battery={watch.battery} size={108} />
                      <Text style={s.galleryName} numberOfLines={1}>{t.name}</Text>
                      <Pressable
                        onPress={() => updateQuick({ theme: t.id }, true)}
                        accessibilityRole="button"
                        accessibilityLabel={active ? `${t.name} active` : `Apply ${t.name}`}
                        style={[s.galleryPill, active && s.galleryPillActive]}
                      >
                        <Text style={[s.galleryPillText, active && { color: C.hi }]}>{active ? 'Active ✓' : 'Apply'}</Text>
                      </Pressable>
                    </Pressable>
                  );
                })}
              </ScrollView>
            </>
          )}

          <SectionHeader title="EYE STYLES" />
          <ScrollView horizontal showsHorizontalScrollIndicator={false} contentContainerStyle={s.galleryRow}>
            {catalog.eyes.map((e) => {
              const active = choice.eyes === e.id;
              return (
                <Pressable
                  key={e.id}
                  onPress={() => updateQuick({ eyes: e.id }, true)}
                  style={[s.galleryCard, { width: 136 }, active && { borderColor: C.hi, borderWidth: 1.5 }]}
                >
                  <Watch choice={{ ...choice, eyes: e.id }} catalog={catalog} facts={live.preview} battery={watch.battery} size={88} />
                  <Text style={s.galleryName} numberOfLines={1}>{e.name}</Text>
                  <Text style={[s.miniFaceTag, active && { color: C.hi }]}>{active ? 'Active ✓' : 'Tap to use'}</Text>
                </Pressable>
              );
            })}
          </ScrollView>
        </ScrollView>
      )}

      {/* TAB 3: ACTIONS */}
      {tab === 'actions' && (
        <ScrollView style={{ flex: 1 }} contentContainerStyle={s.scrollContent}>
          {/* Live Watch Screenshot Card */}
          <View style={s.actionHeroCard}>
            <View style={s.actionHeroHead}>
              <View>
                <Text style={s.heroName}>Watch Screen</Text>
                <Text style={s.heroMeta}>
                  {shot ? formatShotTime(shot.at) : simPreview ? 'Simulated preview' : 'Live 240×240 capture'}
                </Text>
              </View>
              <Pressable
                onPress={captureScreenshot}
                disabled={shotBusy || !isOnline}
                accessibilityRole="button"
                accessibilityLabel="Capture watch screenshot"
                style={({ pressed }) => [s.orangeSmallBtn, (!isOnline || shotBusy) && s.disabledBtn, pressed && { opacity: 0.75 }]}
              >
                {shotBusy ? <ActivityIndicator size="small" color="#000" /> : <Text style={s.orangeSmallBtnText}>Capture</Text>}
              </Pressable>
            </View>

            <View style={{ alignItems: 'center', marginVertical: 14 }}>
              {shot || simPreview ? (
                <Watch
                  choice={choice}
                  catalog={catalog}
                  facts={live.preview}
                  battery={watch.battery}
                  size={172}
                  screenshotUri={shot && !simPreview ? shot.image : null}
                />
              ) : (
                <View style={s.shotEmpty}>
                  <CameraIcon color={C.muted} size={28} />
                  <Text style={s.shotEmptyText}>
                    {shotError || (!canShot ? 'Screenshot endpoint not enabled on bridge yet.' : 'Tap Capture to grab the live watch screen.')}
                  </Text>
                  {(!canShot || !!shotError) && (
                    <Pressable onPress={() => setSimPreview(true)} style={s.secondaryPill}>
                      <Text style={s.secondaryPillText}>Show Simulated Preview</Text>
                    </Pressable>
                  )}
                </View>
              )}
            </View>

            {shot && !simPreview && (
              <View style={s.shotActions}>
                <Pressable
                  onPress={() => Share.share({ message: 'Iris Watch screenshot', url: shot.image }).catch(() => {})}
                  accessibilityRole="button"
                  accessibilityLabel="Share screenshot"
                  style={s.secondaryPill}
                >
                  <ShareIcon color={C.ink} size={15} />
                  <Text style={s.secondaryPillText}>Share</Text>
                </Pressable>
                <Pressable
                  onPress={captureScreenshot}
                  disabled={shotBusy}
                  accessibilityRole="button"
                  accessibilityLabel="Refresh screenshot"
                  style={s.secondaryPill}
                >
                  <RefreshIcon color={C.ink} size={15} />
                  <Text style={s.secondaryPillText}>Refresh</Text>
                </Pressable>
              </View>
            )}
          </View>

          {/* 2x2 Quick Actions Grid */}
          <SectionHeader title="QUICK ACTIONS" />
          <View style={s.tileGrid}>
            <Pressable
              onPress={pingWatch}
              disabled={!isOnline || busy}
              accessibilityRole="button"
              accessibilityLabel="Ping Watch"
              style={({ pressed }) => [s.tile, !isOnline && s.disabledBtn, pressed && { opacity: 0.75 }]}
            >
              <IconBadge color={C.hi}><BellIcon color="#FFF" size={16} /></IconBadge>
              <Text style={s.tileTitle}>Ping Watch</Text>
              <Text style={s.tileSub}>Buzz & wake</Text>
            </Pressable>

            <Pressable
              onPress={() => setSheet('note')}
              disabled={!isOnline}
              accessibilityRole="button"
              accessibilityLabel="Send Note to Watch"
              style={({ pressed }) => [s.tile, !isOnline && s.disabledBtn, pressed && { opacity: 0.75 }]}
            >
              <IconBadge color={C.blue}><SendIcon color="#FFF" size={16} /></IconBadge>
              <Text style={s.tileTitle}>Send Note</Text>
              <Text style={s.tileSub}>Show on screen</Text>
            </Pressable>

            <Pressable
              onPress={() => updateQuick({ sound: !choice.sound }, true)}
              disabled={!canSync}
              accessibilityRole="switch"
              accessibilityLabel="Watch Sound"
              accessibilityState={{ checked: !!choice.sound }}
              style={({ pressed }) => [s.tile, choice.sound && s.tileActive, !canSync && s.disabledBtn, pressed && { opacity: 0.75 }]}
            >
              <IconBadge color={choice.sound ? C.purple : C.elevated}><SpeakerIcon color="#FFF" size={16} /></IconBadge>
              <Text style={s.tileTitle}>Sound</Text>
              <Text style={[s.tileSub, choice.sound && { color: C.purple }]}>{choice.sound ? 'On' : 'Off'}</Text>
            </Pressable>

            <Pressable
              onPress={() => updateQuick({ sleep: !choice.sleep }, true)}
              disabled={!canSync}
              accessibilityRole="switch"
              accessibilityLabel="Auto Sleep"
              accessibilityState={{ checked: !!choice.sleep }}
              style={({ pressed }) => [s.tile, choice.sleep && s.tileActive, !canSync && s.disabledBtn, pressed && { opacity: 0.75 }]}
            >
              <IconBadge color={choice.sleep ? C.indigo : C.elevated}><MoonIcon color="#FFF" size={16} /></IconBadge>
              <Text style={s.tileTitle}>Auto Sleep</Text>
              <Text style={[s.tileSub, choice.sleep && { color: C.indigo }]}>{choice.sleep ? 'On' : 'Off'}</Text>
            </Pressable>
          </View>

          {/* Quick Brightness & Text Size Card */}
          <SectionHeader title="BRIGHTNESS & TEXT SIZE" />
          <InsetCard style={{ padding: 16, gap: 14 }}>
            <View style={{ flexDirection: 'row', justifyContent: 'space-between' }}>
              <Text style={s.rowTitle}>Brightness</Text>
              <Text style={s.rowValue}>{choice.bright}%</Text>
            </View>
            <BrightnessSlider value={choice.bright} disabled={!canSync} onChange={(bright) => updateQuick({ bright })} />
            <View style={[s.sep, { marginLeft: 0 }]} />
            <View style={{ flexDirection: 'row', justifyContent: 'space-between' }}>
              <Text style={s.rowTitle}>Thread Text Size</Text>
              <Text style={s.rowValue}>{TEXT_SIZES[choice.text_sz ?? 1]}</Text>
            </View>
            <TextSizeSegmented value={choice.text_sz ?? 1} disabled={!canSync} onChange={(text_sz) => updateQuick({ text_sz }, true)} />
          </InsetCard>
        </ScrollView>
      )}

      {/* 3-Tab iOS Bottom Navigation */}
      <View style={s.tabBar}>
        {[
          { id: 'watch', label: 'My Watch', Icon: WatchIcon },
          { id: 'gallery', label: 'Face Gallery', Icon: GalleryIcon },
          { id: 'actions', label: 'Actions', Icon: BoltIcon },
        ].map(({ id, label, Icon }) => {
          const active = tab === id;
          return (
            <Pressable
              key={id}
              onPress={() => setTab(id)}
              accessibilityRole="tab"
              accessibilityLabel={label}
              accessibilityState={{ selected: active }}
              style={s.tabItem}
            >
              <Icon color={active ? C.hi : C.muted} size={22} />
              <Text style={[s.tabLabel, active && { color: C.hi }]}>{label}</Text>
            </Pressable>
          );
        })}
      </View>

      {/* SHEET: DISPLAY & BRIGHTNESS */}
      <Sheet visible={sheet === 'display'} title="Display & Brightness" onClose={() => setSheet(null)}>
        <SectionHeader title="BRIGHTNESS" />
        <InsetCard style={{ padding: 16, gap: 10 }}>
          <View style={{ flexDirection: 'row', justifyContent: 'space-between' }}>
            <Text style={s.rowTitle}>Watch Screen</Text>
            <Text style={s.rowValue}>{choice.bright}%</Text>
          </View>
          <BrightnessSlider value={choice.bright} disabled={!canSync} onChange={(bright) => updateQuick({ bright })} />
        </InsetCard>

        <SectionHeader title="TEXT SIZE (CHATS & ANSWERS)" />
        <InsetCard style={{ padding: 16, gap: 14 }}>
          <View style={s.textPreviewBox}>
            <Text
              style={{
                color: C.ink,
                fontSize: choice.text_sz === 0 ? 15 : choice.text_sz === 2 ? 24 : 19,
                lineHeight: choice.text_sz === 0 ? 20 : choice.text_sz === 2 ? 30 : 24,
              }}
            >
              Chat & answers look like this on your watch.
            </Text>
          </View>
          <TextSizeSegmented value={choice.text_sz ?? 1} disabled={!canSync} onChange={(text_sz) => updateQuick({ text_sz }, true)} />
        </InsetCard>

        <SectionHeader title="WAKE & SLEEP" />
        <InsetCard>
          <SettingRow
            title="Auto Sleep"
            subtitle="Turn screen off when idle"
            right={
              <Switch
                accessibilityLabel="Auto Sleep"
                value={!!choice.sleep}
                disabled={!canSync}
                onValueChange={(sleep) => updateQuick({ sleep }, true)}
                trackColor={{ true: C.ok, false: C.elevated }}
              />
            }
            isLast
          />
        </InsetCard>
      </Sheet>

      {/* SHEET: SOUNDS & HAPTICS */}
      <Sheet visible={sheet === 'sounds'} title="Sounds & Haptics" onClose={() => setSheet(null)}>
        <SectionHeader title="AUDIO" />
        <InsetCard>
          <SettingRow
            title="Voice & Sound"
            subtitle="Read replies and play chimes on watch"
            right={
              <Switch
                accessibilityLabel="Voice and Sound"
                value={!!choice.sound}
                disabled={!canSync}
                onValueChange={(sound) => updateQuick({ sound }, true)}
                trackColor={{ true: C.ok, false: C.elevated }}
              />
            }
            isLast
          />
        </InsetCard>
        <SectionHeader title="TEST" />
        <InsetCard>
          <SettingRow
            title="Send Test Ping"
            subtitle="Buzz and wake your watch"
            onPress={pingWatch}
            disabled={!isOnline || busy}
            isLast
          />
        </InsetCard>
      </Sheet>

      {/* SHEET: SCREENS & ORDER */}
      <Sheet visible={sheet === 'screens'} title="Screens & Order" onClose={() => setSheet(null)}>
        <Text style={s.sheetNote}>Choose which screens appear when swiping left/right from Chief of Staff.</Text>
        <InsetCard>
          {order.map((k, i) => {
            const on = choice.screens.includes(k);
            const lastActive = i >= choice.screens.length - 1;
            return (
              <SettingRow
                key={k}
                title={screens[k][0]}
                subtitle={screens[k][1]}
                isLast={i === order.length - 1}
                right={
                  <View style={{ flexDirection: 'row', alignItems: 'center', gap: 8 }}>
                    <Pressable
                      accessibilityRole="button"
                      accessibilityLabel={`Move ${screens[k][0]} up`}
                      disabled={!on || i === 0}
                      onPress={() => moveScreen(i, -1)}
                      style={[s.stepBtn, (!on || i === 0) && { opacity: 0.25 }]}
                    >
                      <Text style={s.stepBtnText}>↑</Text>
                    </Pressable>
                    <Pressable
                      accessibilityRole="button"
                      accessibilityLabel={`Move ${screens[k][0]} down`}
                      disabled={!on || lastActive}
                      onPress={() => moveScreen(i, 1)}
                      style={[s.stepBtn, (!on || lastActive) && { opacity: 0.25 }]}
                    >
                      <Text style={s.stepBtnText}>↓</Text>
                    </Pressable>
                    <Switch
                      accessibilityLabel={`Show ${screens[k][0]}`}
                      value={on}
                      onValueChange={() => toggleScreen(k)}
                      trackColor={{ true: C.ok, false: C.elevated }}
                    />
                  </View>
                }
              />
            );
          })}
        </InsetCard>
      </Sheet>

      {/* SHEET: WI-FI */}
      <Sheet visible={sheet === 'wifi'} title="Wi-Fi" onClose={() => setSheet(null)}>
        {live.net ? (
          <>
            <SectionHeader title="SAVED NETWORKS" />
            <InsetCard>
              {(live.net.nets || []).filter(Boolean).map((name, idx) => {
                const slot = live.net.nets.indexOf(name);
                const active = slot === live.net.slot;
                return (
                  <SettingRow
                    key={`${slot}-${name}`}
                    title={name}
                    subtitle={active ? (live.net.online ? 'Connected' : 'Connecting...') : slot === 0 ? 'Home fallback' : 'Saved'}
                    isLast={idx === (live.net.nets || []).filter(Boolean).length - 1}
                    right={
                      <View style={{ flexDirection: 'row', gap: 8 }}>
                        {!active && (
                          <Pressable onPress={() => netAction('/wifi/select', { slot }, `Switching to ${name}.`)} style={s.smallPill}>
                            <Text style={s.smallPillText}>Use</Text>
                          </Pressable>
                        )}
                        {slot > 0 && (
                          <Pressable onPress={() => netAction('/wifi/forget', { slot }, `Forgot ${name}.`)} style={s.smallPill}>
                            <Text style={[s.smallPillText, { color: C.bad }]}>Forget</Text>
                          </Pressable>
                        )}
                      </View>
                    }
                  />
                );
              })}
            </InsetCard>

            <SectionHeader title="ADD 2.4 GHZ WI-FI" />
            <InsetCard style={{ padding: 14, gap: 10 }}>
              <TextInput
                accessibilityLabel="Wi-Fi name"
                style={s.fieldInput}
                value={ssid}
                onChangeText={setSsid}
                autoCapitalize="none"
                autoCorrect={false}
                placeholder="Wi-Fi name (SSID)"
                placeholderTextColor={C.muted}
              />
              <TextInput
                accessibilityLabel="Wi-Fi password"
                style={s.fieldInput}
                value={wifiPass}
                onChangeText={setWifiPass}
                secureTextEntry
                autoCapitalize="none"
                autoCorrect={false}
                placeholder="Password (8+ chars, blank if open)"
                placeholderTextColor={C.muted}
              />
              <Pressable
                disabled={busy || !ssid.trim()}
                onPress={async () => {
                  await netAction('/wifi/add', { ssid: ssid.trim(), password: wifiPass }, `Saved ${ssid.trim()}.`);
                  setSsid('');
                  setWifiPass('');
                }}
                style={[s.primaryBtn, (busy || !ssid.trim()) && s.disabledBtn]}
              >
                <Text style={s.primaryBtnText}>Save Wi-Fi to Watch</Text>
              </Pressable>
            </InsetCard>

            <SectionHeader title="CAPTIVE PORTAL" />
            <InsetCard>
              <SettingRow
                title="Setup Hotspot"
                subtitle={live.net.portal ? 'Join the watch setup network' : 'Add Wi-Fi from Safari anywhere'}
                right={
                  <Switch
                    accessibilityLabel="Setup hotspot"
                    value={!!live.net.portal}
                    disabled={busy}
                    onValueChange={(on) => netAction('/wifi/portal', { on }, on ? 'Hotspot started.' : 'Hotspot stopped.')}
                    trackColor={{ true: C.ok, false: C.elevated }}
                  />
                }
                isLast
              />
            </InsetCard>
          </>
        ) : (
          <Text style={s.sheetNote}>Connect the watch to manage Wi-Fi networks.</Text>
        )}
      </Sheet>

      {/* SHEET: RESET & PAIRING */}
      <Sheet visible={sheet === 'reset'} title="Reset & Pairing" onClose={() => setSheet(null)}>
        <SectionHeader title="WATCH LOOK" />
        <InsetCard>
          <SettingRow
            title="Reset Watch Look"
            subtitle="Restore default theme, eyes, and widgets"
            onPress={() => Alert.alert('Reset Watch Look', 'Restore the watch to its default look?', [
              { text: 'Cancel', style: 'cancel' },
              {
                text: 'Reset',
                style: 'destructive',
                onPress: async () => {
                  setBusy(true);
                  try {
                    await call(mac, '/reset', { token, body: {} });
                    await refresh();
                    setSaved((prev) => ({ ...prev, draft: null }));
                    setSheet(null);
                    setToast('Default watch look restored.');
                  } catch (e) { setToast(e.message); }
                  setBusy(false);
                },
              },
            ])}
            isLast
          />
        </InsetCard>

        <SectionHeader title="THIS IPHONE" />
        <InsetCard>
          <SettingRow
            title="Forget Connection"
            subtitle={`Paired with ${mac}`}
            onPress={() => Alert.alert('Forget Connection', 'You will need a new 6-digit code from the watch to pair again.', [
              { text: 'Cancel', style: 'cancel' },
              {
                text: 'Forget',
                style: 'destructive',
                onPress: () => {
                  setSheet(null);
                  setLive(null);
                  setSaved((prev) => ({ ...prev, token: '', draft: null }));
                },
              },
            ])}
            isLast
          />
        </InsetCard>
      </Sheet>

      {/* SHEET: CONNECTION INFO */}
      <Sheet visible={sheet === 'connection'} title="Connection" onClose={() => setSheet(null)}>
        <InsetCard>
          <SettingRow title="Status" value={pill.text} />
          <SettingRow title="Mac Bridge" value={mac} />
          <SettingRow title="Firmware" value={watch.firmware ? `v${watch.firmware}` : 'Unknown'} />
          <SettingRow title="Battery" value={watch.battery != null ? `${watch.battery}%` : '--'} isLast />
        </InsetCard>
        <Pressable onPress={() => { refresh(); setSheet(null); }} style={[s.primaryBtn, { marginTop: 18 }]}>
          <Text style={s.primaryBtnText}>Refresh Connection</Text>
        </Pressable>
      </Sheet>

      {/* SHEET: SEND QUICK NOTE */}
      <Sheet visible={sheet === 'note'} title="Send Note to Watch" onClose={() => setSheet(null)}>
        <Text style={s.sheetNote}>Shows a quick notification right on your watch screen.</Text>
        <InsetCard style={{ padding: 14, gap: 12 }}>
          <TextInput
            accessibilityLabel="Note text"
            style={[s.fieldInput, { minHeight: 84, textAlignVertical: 'top' }]}
            value={noteText}
            onChangeText={setNoteText}
            maxLength={140}
            multiline
            placeholder="Type a short note..."
            placeholderTextColor={C.muted}
          />
          <Text style={s.charCount}>{noteText.trim().length}/140</Text>
          <Pressable
            disabled={busy || !noteText.trim()}
            onPress={sendNote}
            style={[s.primaryBtn, (busy || !noteText.trim()) && s.disabledBtn]}
          >
            <Text style={s.primaryBtnText}>{busy ? 'Sending...' : 'Send to Watch'}</Text>
          </Pressable>
        </InsetCard>
      </Sheet>

      {/* SHEET: CUSTOMIZE FACE */}
      <Sheet
        visible={sheet === 'customize' && !!customDraft}
        title="Customize Face"
        onClose={() => setSheet(null)}
        rightLabel="Apply"
        onRight={applyCustomize}
      >
        {customDraft && (
          <>
            <View style={{ alignItems: 'center', marginBottom: 8 }}>
              <Watch
                choice={customDraft}
                catalog={catalog}
                facts={live.preview}
                battery={watch.battery}
                size={188}
                editing
                spot={customSpot}
                onSpot={setCustomSpot}
              />
              <Text style={[s.sheetNote, { marginTop: 10, marginBottom: 4 }]}>
                Tap any slot on the watch ({SPOT_NAMES[customSpot]})
              </Text>
            </View>

            <SectionHeader title={`COMPLICATION: ${SPOT_NAMES[customSpot].toUpperCase()}`} />
            <ScrollView horizontal showsHorizontalScrollIndicator={false} contentContainerStyle={s.swatchRow}>
              {catalog.widgets
                .filter((w) => w.kind !== 'chief' || customSpot === 1 || customSpot === 3)
                .map((w) => {
                  const active = customDraft.slots[customSpot] === w.id;
                  return (
                    <Pressable
                      key={w.id}
                      onPress={() => setCustomDraft((d) => ({
                        ...d,
                        slots: d.slots.map((v, idx) => (idx === customSpot ? w.id : v)),
                      }))}
                      accessibilityRole="button"
                      accessibilityState={{ selected: active }}
                      style={[s.widgetChip, active && s.widgetChipActive]}
                    >
                      <Text style={[s.widgetChipText, active && { color: '#000', fontWeight: '700' }]}>{w.name}</Text>
                    </Pressable>
                  );
                })}
            </ScrollView>

            <SectionHeader title="COLOR THEME" />
            <ScrollView horizontal showsHorizontalScrollIndicator={false} contentContainerStyle={s.swatchRow}>
              {catalog.themes.map((t) => {
                const active = customDraft.theme === t.id;
                return (
                  <Pressable
                    key={t.id}
                    onPress={() => setCustomDraft((d) => ({ ...d, theme: t.id }))}
                    accessibilityRole="button"
                    accessibilityLabel={t.name}
                    accessibilityState={{ selected: active }}
                    style={{ alignItems: 'center', gap: 6 }}
                  >
                    <View style={[s.swatchOuter, active && { borderColor: C.hi }]}>
                      <View style={[s.swatchCircle, { backgroundColor: `#${t.bg}` }]}>
                        <View style={[s.swatchHalf, { backgroundColor: `#${t.eyes}` }]} />
                        {active && (
                          <View style={s.swatchCheck}>
                            <CheckIcon color="#000" size={13} />
                          </View>
                        )}
                      </View>
                    </View>
                    <Text style={[s.swatchLabel, active && { color: C.hi }]} numberOfLines={1}>{t.name}</Text>
                  </Pressable>
                );
              })}
            </ScrollView>

            <SectionHeader title="EYE STYLE" />
            <ScrollView horizontal showsHorizontalScrollIndicator={false} contentContainerStyle={s.swatchRow}>
              {catalog.eyes.map((e) => {
                const active = customDraft.eyes === e.id;
                return (
                  <Pressable
                    key={e.id}
                    onPress={() => setCustomDraft((d) => ({ ...d, eyes: e.id }))}
                    accessibilityRole="button"
                    accessibilityState={{ selected: active }}
                    style={[s.widgetChip, active && s.widgetChipActive]}
                  >
                    <Text style={[s.widgetChipText, active && { color: '#000', fontWeight: '700' }]}>{e.name}</Text>
                  </Pressable>
                );
              })}
            </ScrollView>

            <Pressable onPress={applyCustomize} style={[s.primaryBtn, { marginTop: 22 }]}>
              <Text style={s.primaryBtnText}>Apply to Watch</Text>
            </Pressable>
          </>
        )}
      </Sheet>
    </SafeAreaView>
  );
}

export default function App() {
  return (
    <SafeAreaProvider>
      <Main />
    </SafeAreaProvider>
  );
}

const s = StyleSheet.create({
  screen: { flex: 1, backgroundColor: C.bg },
  centerScreen: { alignItems: 'center', justifyContent: 'center', padding: 28 },
  loadingTitle: { color: C.ink, fontSize: 22, fontWeight: '700', marginTop: 20 },
  loadingSub: { color: C.dim, fontSize: 15, marginTop: 6, textAlign: 'center' },

  header: {
    flexDirection: 'row',
    alignItems: 'center',
    justifyContent: 'space-between',
    paddingHorizontal: 16,
    paddingTop: 8,
    paddingBottom: 10,
  },
  largeTitle: { color: C.ink, fontSize: 34, fontWeight: '700', letterSpacing: -0.4 },
  statusPill: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 6,
    backgroundColor: C.card,
    paddingHorizontal: 10,
    paddingVertical: 6,
    borderRadius: 99,
    borderWidth: StyleSheet.hairlineWidth,
    borderColor: C.line,
  },
  statusDot: { width: 7, height: 7, borderRadius: 4 },
  statusText: { color: C.ink, fontSize: 12, fontWeight: '500' },

  toast: {
    marginHorizontal: 16,
    marginBottom: 8,
    backgroundColor: C.elevated,
    borderRadius: 12,
    paddingHorizontal: 14,
    paddingVertical: 10,
    borderWidth: StyleSheet.hairlineWidth,
    borderColor: C.line,
  },
  toastText: { color: C.ink, fontSize: 14, textAlign: 'center', fontWeight: '500' },

  scrollContent: { paddingHorizontal: 16, paddingBottom: 28 },

  heroCard: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 16,
    backgroundColor: C.card,
    borderRadius: 20,
    padding: 16,
  },
  heroInfo: { flex: 1, gap: 6 },
  heroName: { color: C.ink, fontSize: 18, fontWeight: '600' },
  heroMeta: { color: C.dim, fontSize: 13 },
  batRow: { flexDirection: 'row', alignItems: 'center', gap: 8, marginTop: 2 },
  batTrack: { flex: 1, height: 6, borderRadius: 3, backgroundColor: C.elevated, overflow: 'hidden' },
  batFill: { height: 6, borderRadius: 3 },
  batLabel: { fontSize: 12, fontWeight: '600' },
  heroPills: { flexDirection: 'row', gap: 8, marginTop: 6 },
  heroBtn: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 5,
    backgroundColor: C.elevated,
    height: 36,
    paddingHorizontal: 12,
    borderRadius: 18,
  },
  heroBtnText: { color: C.ink, fontSize: 13, fontWeight: '600' },

  sectionHead: {
    flexDirection: 'row',
    alignItems: 'center',
    justifyContent: 'space-between',
    marginTop: 22,
    marginBottom: 8,
    paddingHorizontal: 4,
  },
  sectionTitle: { color: C.dim, fontSize: 13, fontWeight: '600', letterSpacing: 0.4 },
  sectionAction: { color: C.hi, fontSize: 15, fontWeight: '500' },

  facesStrip: { gap: 12, paddingRight: 8 },
  miniFaceCard: {
    width: 98,
    backgroundColor: C.card,
    borderRadius: 16,
    paddingVertical: 10,
    paddingHorizontal: 8,
    alignItems: 'center',
    gap: 5,
    borderWidth: 2,
    borderColor: 'transparent',
  },
  miniFaceActive: { borderColor: C.hi },
  miniFaceName: { color: C.ink, fontSize: 12, fontWeight: '600' },
  miniFaceTag: { color: C.dim, fontSize: 11, fontWeight: '500' },

  card: {
    backgroundColor: C.card,
    borderRadius: 12,
    overflow: 'hidden',
  },
  row: {
    flexDirection: 'row',
    alignItems: 'center',
    minHeight: 50,
    paddingHorizontal: 14,
    paddingVertical: 10,
    gap: 12,
  },
  badge: { width: 28, height: 28, borderRadius: 7, alignItems: 'center', justifyContent: 'center' },
  rowBody: { flex: 1 },
  rowTitle: { color: C.ink, fontSize: 17, fontWeight: '400' },
  rowSub: { color: C.dim, fontSize: 13, marginTop: 1 },
  rowValue: { color: C.dim, fontSize: 16, maxWidth: 130 },
  sep: { height: StyleSheet.hairlineWidth, backgroundColor: C.line },

  galleryRow: { gap: 12, paddingRight: 8 },
  galleryCard: {
    width: 156,
    backgroundColor: C.card,
    borderRadius: 18,
    padding: 14,
    alignItems: 'center',
    gap: 10,
  },
  galleryName: { color: C.ink, fontSize: 15, fontWeight: '600' },
  galleryPill: {
    backgroundColor: C.hi,
    paddingHorizontal: 18,
    paddingVertical: 7,
    borderRadius: 99,
  },
  galleryPillActive: { backgroundColor: C.elevated },
  galleryPillText: { color: '#000', fontSize: 13, fontWeight: '700' },

  actionHeroCard: {
    backgroundColor: C.card,
    borderRadius: 20,
    padding: 16,
  },
  actionHeroHead: { flexDirection: 'row', justifyContent: 'space-between', alignItems: 'center' },
  orangeSmallBtn: {
    backgroundColor: C.hi,
    paddingHorizontal: 16,
    height: 36,
    borderRadius: 18,
    alignItems: 'center',
    justifyContent: 'center',
    minWidth: 84,
  },
  orangeSmallBtnText: { color: '#000', fontSize: 14, fontWeight: '700' },
  shotEmpty: {
    width: '100%',
    minHeight: 140,
    borderRadius: 16,
    backgroundColor: C.elevated,
    alignItems: 'center',
    justifyContent: 'center',
    padding: 18,
    gap: 10,
  },
  shotEmptyText: { color: C.dim, fontSize: 13, textAlign: 'center' },
  shotActions: { flexDirection: 'row', justifyContent: 'center', gap: 12 },

  tileGrid: { flexDirection: 'row', flexWrap: 'wrap', gap: 12 },
  tile: {
    width: '48%',
    flexGrow: 1,
    minHeight: 96,
    backgroundColor: C.card,
    borderRadius: 18,
    padding: 14,
    justifyContent: 'space-between',
    borderWidth: 1,
    borderColor: 'transparent',
  },
  tileActive: { borderColor: '#3A3A3C' },
  tileTitle: { color: C.ink, fontSize: 16, fontWeight: '600', marginTop: 10 },
  tileSub: { color: C.dim, fontSize: 12 },

  sliderWrap: { flexDirection: 'row', alignItems: 'center', gap: 12 },
  sliderTrackOuter: { flex: 1, height: 34, justifyContent: 'center' },
  sliderTrack: { height: 6, borderRadius: 3, backgroundColor: C.elevated, overflow: 'hidden' },
  sliderFill: { height: 6, backgroundColor: C.hi },
  sliderThumb: {
    position: 'absolute',
    marginLeft: -12,
    width: 24,
    height: 24,
    borderRadius: 12,
    backgroundColor: '#FFF',
    shadowColor: '#000',
    shadowOpacity: 0.35,
    shadowRadius: 4,
    shadowOffset: { width: 0, height: 2 },
  },

  segWrap: { flexDirection: 'row', backgroundColor: C.elevated, borderRadius: 10, padding: 3, gap: 4 },
  segBtn: { flex: 1, height: 40, borderRadius: 8, alignItems: 'center', justifyContent: 'center' },
  segBtnActive: { backgroundColor: C.hi },
  segText: { color: C.ink, fontWeight: '600' },
  segTextActive: { color: '#000', fontWeight: '700' },

  textPreviewBox: { backgroundColor: '#000', borderRadius: 12, padding: 14, minHeight: 72, justifyContent: 'center' },

  tabBar: {
    flexDirection: 'row',
    backgroundColor: C.bar,
    borderTopWidth: StyleSheet.hairlineWidth,
    borderTopColor: C.elevated,
    height: 58,
    paddingTop: 6,
    paddingBottom: 4,
  },
  tabItem: { flex: 1, alignItems: 'center', justifyContent: 'center', gap: 3 },
  tabLabel: { color: C.muted, fontSize: 11, fontWeight: '500' },

  sheetBg: { flex: 1, backgroundColor: C.bg },
  sheetHeader: {
    flexDirection: 'row',
    alignItems: 'center',
    justifyContent: 'space-between',
    paddingHorizontal: 16,
    height: 52,
    borderBottomWidth: StyleSheet.hairlineWidth,
    borderBottomColor: C.line,
  },
  sheetSide: { width: 64 },
  sheetTitle: { color: C.ink, fontSize: 17, fontWeight: '600', flex: 1, textAlign: 'center' },
  sheetAction: { color: C.hi, fontSize: 17, fontWeight: '600' },
  sheetBody: { padding: 16, paddingBottom: 36 },
  sheetNote: { color: C.dim, fontSize: 14, marginBottom: 14, textAlign: 'center' },

  primaryBtn: {
    backgroundColor: C.hi,
    height: 50,
    borderRadius: 14,
    alignItems: 'center',
    justifyContent: 'center',
    paddingHorizontal: 20,
    width: '100%',
  },
  primaryBtnText: { color: '#000', fontSize: 17, fontWeight: '700' },
  disabledBtn: { opacity: 0.4 },
  secondaryPill: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 6,
    backgroundColor: C.elevated,
    paddingHorizontal: 16,
    height: 40,
    borderRadius: 20,
  },
  secondaryPillText: { color: C.ink, fontSize: 14, fontWeight: '600' },

  stepBtn: { width: 34, height: 34, borderRadius: 9, backgroundColor: C.elevated, alignItems: 'center', justifyContent: 'center' },
  stepBtnText: { color: C.ink, fontSize: 16, fontWeight: '600' },
  smallPill: { backgroundColor: C.elevated, paddingHorizontal: 12, paddingVertical: 6, borderRadius: 99 },
  smallPillText: { color: C.ink, fontSize: 13, fontWeight: '600' },

  fieldInput: { backgroundColor: C.elevated, color: C.ink, borderRadius: 10, paddingHorizontal: 12, paddingVertical: 12, fontSize: 16 },
  charCount: { color: C.dim, fontSize: 12, textAlign: 'right' },

  swatchRow: { gap: 10, paddingRight: 8, paddingVertical: 4 },
  widgetChip: { backgroundColor: C.card, paddingHorizontal: 14, height: 40, borderRadius: 12, alignItems: 'center', justifyContent: 'center' },
  widgetChipActive: { backgroundColor: C.hi },
  widgetChipText: { color: C.ink, fontSize: 14, fontWeight: '500' },
  swatchOuter: { width: 46, height: 46, borderRadius: 23, borderWidth: 2, borderColor: 'transparent', alignItems: 'center', justifyContent: 'center' },
  swatchCircle: { width: 38, height: 38, borderRadius: 19, overflow: 'hidden', borderWidth: 1, borderColor: '#ffffff33', alignItems: 'center', justifyContent: 'center' },
  swatchHalf: { position: 'absolute', right: 0, top: 0, bottom: 0, width: 19 },
  swatchCheck: { width: 20, height: 20, borderRadius: 10, backgroundColor: C.hi, alignItems: 'center', justifyContent: 'center' },
  swatchLabel: { color: C.dim, fontSize: 11, maxWidth: 64 },

  pairWrap: { flexGrow: 1, alignItems: 'center', justifyContent: 'center', padding: 24 },
  pairTitle: { color: C.ink, fontSize: 28, fontWeight: '700', marginBottom: 8 },
  pairSub: { color: C.dim, fontSize: 15, textAlign: 'center', marginBottom: 24 },
  pairCodeCard: { width: '100%', backgroundColor: C.card, borderRadius: 18, padding: 18, marginTop: 18, gap: 14 },
  pairLabel: { color: C.dim, fontSize: 14, textAlign: 'center' },
  codeBoxes: { flexDirection: 'row', justifyContent: 'space-between', gap: 8 },
  codeBox: { flex: 1, height: 52, borderRadius: 10, backgroundColor: C.elevated, borderWidth: 1.5, borderColor: C.line, alignItems: 'center', justifyContent: 'center' },
  codeDigit: { color: C.ink, fontSize: 24, fontWeight: '700' },
  codeInput: { backgroundColor: C.elevated, color: C.ink, borderRadius: 10, padding: 12, fontSize: 20, textAlign: 'center', letterSpacing: 6 },
  macInput: { width: '100%', backgroundColor: C.card, color: C.ink, borderRadius: 12, padding: 14, fontSize: 16, marginTop: 8, textAlign: 'center' },
  linkText: { color: C.hi, fontSize: 14, fontWeight: '500' },
  errorText: { color: C.bad, fontSize: 14, marginTop: 14, textAlign: 'center' },
  warnBox: { marginTop: 16, backgroundColor: '#2c1616', borderRadius: 12, padding: 12, gap: 4 },
  warnText: { color: C.bad, fontSize: 13 },
});
