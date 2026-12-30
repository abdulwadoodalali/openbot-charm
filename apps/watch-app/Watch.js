import { Image, Pressable, StyleSheet, Text, View } from 'react-native';
import { C } from './theme';

const hex = (c) => `#${c}`;

// The same words the Mac puts on the watch.
export function widgetText(w, facts, battery) {
  const now = new Date();
  if (!w) return '';
  if (w.kind === 'time') return `${now.getHours()}:${String(now.getMinutes()).padStart(2, '0')}`;
  if (w.kind === 'battery') return `${battery ?? 100}%`;
  if (w.kind === 'chief') return '❚❚ Chief';
  if (w.kind === 'date') return now.toDateString().slice(0, 3) + ` ${now.getDate()} ` + now.toDateString().slice(4, 7);
  if (w.kind === 'working') return `${facts?.working ?? 0} working`;
  if (w.kind === 'waiting') return `${facts?.waiting ?? 0} waiting`;
  if (w.kind === 'cpu') return facts?.cpu == null ? 'CPU' : `CPU ${facts.cpu}%`;
  if (w.kind === 'memory') return facts?.memory == null ? 'Mem' : `Mem ${facts.memory}%`;
  if (w.kind === 'countdown') {
    const [y, m, d] = w.date.split('-').map(Number);
    const days = Math.round((new Date(y, m - 1, d) - new Date(now.getFullYear(), now.getMonth(), now.getDate())) / 86400000);
    if (days > 0) return `${days}d ${w.label ?? ''}`.trim();
    return days === 0 ? `${w.label ?? ''} today`.trim() : (w.label ?? '');
  }
  return w.kind === 'text' ? w.text : '';
}

export default function Watch({
  choice,
  catalog,
  facts = {},
  battery = 100,
  view = 'chief',
  size = 112,
  editing = false,
  spot = 1,
  onSpot,
  screenshotUri = null,
}) {
  const s = size / 240;
  const px = (n) => n * s;
  const pad = Math.max(5, Math.round(size * 0.085));
  const faceRadius = Math.max(14, Math.round(size * 0.18));
  const caseRadius = faceRadius + pad;
  const nubH = Math.max(14, Math.round(size * 0.22));
  const nubW = Math.max(3, Math.round(size * 0.032));

  const theme = catalog?.themes?.find((t) => t.id === choice?.theme) ?? catalog?.themes?.[0] ?? {
    bg: '000000', ink: 'ffffff', eyes: 'ffffff', accent: '6fffc4',
  };
  const shape = catalog?.eyes?.find((e) => e.id === choice?.eyes) ?? catalog?.eyes?.[0] ?? { w: 100, h: 100 };
  const fontSize = Math.max(7, Math.round(13 * s));
  const ink = { color: hex(theme.ink), fontSize, fontWeight: '500' };
  const clock = widgetText({ kind: 'time' }, facts, battery);

  const eyeW = px(44) * (shape.w / 100);
  const eyeH = px(87) * (shape.h / 100);

  const spots = [
    { left: px(10), top: px(8), width: px(62), alignItems: 'flex-start' },
    { left: px(72), top: px(8), width: px(96) },
    { right: px(10), top: px(8), width: px(62), alignItems: 'flex-end' },
    { left: px(10), right: px(10), top: px(160) },
  ];

  const rows = (list) => (
    <View style={[w.center, { top: px(28), bottom: px(28), left: px(16), right: px(16), gap: px(8) }]}>
      {list.map((body) => (
        <View key={body} style={[w.row, { borderColor: hex(theme.ink) + '33', borderRadius: px(12), paddingVertical: px(8) }]}>
          <Text numberOfLines={1} style={ink}>{body}</Text>
        </View>
      ))}
    </View>
  );

  return (
    <View style={{ position: 'relative', alignSelf: 'center', paddingRight: nubW }}>
      <View
        style={{
          padding: pad,
          borderRadius: caseRadius,
          backgroundColor: '#2C2C2E',
          borderWidth: Math.max(1.5, size * 0.012),
          borderColor: '#48484A',
          shadowColor: '#000',
          shadowOpacity: 0.45,
          shadowRadius: 10,
          shadowOffset: { width: 0, height: 4 },
        }}
      >
        <View style={{ width: size, height: size, borderRadius: faceRadius, overflow: 'hidden', backgroundColor: hex(theme.bg) }}>
          {screenshotUri ? (
            <Image source={{ uri: screenshotUri }} style={{ width: size, height: size }} resizeMode="cover" />
          ) : (
            <>
              {view === 'chief' && (
                <>
                  {[62, 178].map((x) => (
                    <View
                      key={x}
                      style={{
                        position: 'absolute',
                        left: px(x) - eyeW / 2,
                        top: px(106) - eyeH / 2,
                        width: eyeW,
                        height: eyeH,
                        borderRadius: Math.min(eyeW, eyeH) / 2,
                        backgroundColor: hex(theme.eyes),
                      }}
                    />
                  ))}
                  {['#24b9c9', '#d5bd2c', '#c9a87c', '#7c4bd0'].map((c, i) => (
                    <View
                      key={c}
                      style={{
                        position: 'absolute',
                        top: px(196),
                        left: px(40 + i * 45),
                        width: px(26),
                        height: px(26),
                        borderRadius: px(13),
                        backgroundColor: c,
                      }}
                    />
                  ))}
                  {(choice?.slots || []).map((id, i) => {
                    const widget = catalog?.widgets?.find((x) => x.id === id);
                    let value = widgetText(widget, facts, battery);
                    if (i === 3 && widget?.kind === 'chief') value = 'Hold me to ask';
                    const color = widget?.color ? hex(widget.color) : hex(i === 1 ? theme.accent : theme.ink);
                    return (
                      <Pressable
                        key={i}
                        disabled={!editing}
                        onPress={() => onSpot?.(i)}
                        accessibilityRole="button"
                        accessibilityLabel={`Complication slot ${i + 1}: ${widget?.name ?? 'empty'}`}
                        accessibilityState={{ selected: editing && spot === i }}
                        style={[
                          w.spot,
                          spots[i],
                          { height: Math.max(14, px(28)), borderRadius: Math.max(4, px(8)) },
                          editing && { borderColor: hex(theme.ink) + '66' },
                          editing && spot === i && { borderStyle: 'solid', borderWidth: 1.5, borderColor: C.hi, backgroundColor: '#FF9F0A22' },
                        ]}
                      >
                        <Text numberOfLines={1} style={[ink, { color }]}>{value || (editing ? '+' : '')}</Text>
                      </Pressable>
                    );
                  })}
                </>
              )}
              {view === 'remote' && (
                <View style={{ flex: 1, margin: px(10), borderRadius: px(32), backgroundColor: '#6e2823', alignItems: 'center', justifyContent: 'center' }}>
                  <Text style={{ position: 'absolute', top: px(14), color: '#e6c7c1', fontSize: Math.max(10, px(20)) }}>^</Text>
                  <Text style={{ position: 'absolute', bottom: px(14), color: '#e6c7c1', fontSize: Math.max(10, px(20)) }}>v</Text>
                  <Text style={{ position: 'absolute', left: px(16), color: '#e6c7c1', fontSize: Math.max(10, px(20)) }}>{'<'}</Text>
                  <Text style={{ position: 'absolute', right: px(16), color: '#e6c7c1', fontSize: Math.max(10, px(20)) }}>{'>'}</Text>
                  <View style={{ width: px(76), height: px(76), borderRadius: px(38), borderWidth: Math.max(1, px(2)), borderColor: '#b87670', backgroundColor: '#6b2823' }} />
                </View>
              )}
              {view === 'team' && ['#24b9c9', '#d5bd2c', '#7c4bd0'].map((c, i) => (
                <View key={c} style={{ position: 'absolute', top: px(88), left: px(24 + i * 68), width: px(56), height: px(56), borderRadius: px(28), backgroundColor: c }} />
              ))}
              {view === 'clock' && (
                <View style={[w.center, { top: px(28), bottom: px(28), left: px(14), right: px(14) }]}>
                  <Text style={{ color: hex(theme.ink), fontSize: Math.max(16, Math.round(54 * s)), fontWeight: '600' }}>{clock}</Text>
                  <Text style={[ink, { color: hex(theme.accent) }]}>{widgetText({ kind: 'date' }, facts, battery)}</Text>
                </View>
              )}
              {view === 'inbox' && rows(['Questions from agents', 'and their replies'])}
              {view === 'stats' && rows([widgetText({ kind: 'cpu' }, facts), widgetText({ kind: 'memory' }, facts)])}
              <View pointerEvents="none" style={[StyleSheet.absoluteFill, { backgroundColor: '#000', opacity: (100 - (choice?.bright ?? 100)) / 160 }]} />
            </>
          )}
        </View>
      </View>
      {/* Side button / crown nub */}
      <View
        style={{
          position: 'absolute',
          right: 0,
          top: Math.round((size + pad * 2) * 0.28),
          width: nubW + 1,
          height: nubH,
          borderTopRightRadius: nubW,
          borderBottomRightRadius: nubW,
          backgroundColor: '#545458',
        }}
      />
    </View>
  );
}

const w = StyleSheet.create({
  spot: { position: 'absolute', borderWidth: 1, borderStyle: 'dashed', borderColor: 'transparent', alignItems: 'center', justifyContent: 'center' },
  center: { position: 'absolute', alignItems: 'center', justifyContent: 'center' },
  row: { alignSelf: 'stretch', alignItems: 'center', borderWidth: 1 },
});
