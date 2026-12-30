import Svg, { Circle, Line, Path, Rect } from 'react-native-svg';

export function WatchIcon({ color = '#FFF', size = 22 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Rect x="6" y="5" width="12" height="14" rx="3.5" stroke={color} strokeWidth="2" />
      <Path d="M9 5V2.5C9 2.2 9.2 2 9.5 2H14.5C14.8 2 15 2.2 15 2.5V5" stroke={color} strokeWidth="1.8" />
      <Path d="M9 19V21.5C9 21.8 9.2 22 9.5 22H14.5C14.8 22 15 21.8 15 21.5V19" stroke={color} strokeWidth="1.8" />
      <Line x1="19" y1="9" x2="20.5" y2="9" stroke={color} strokeWidth="2" strokeLinecap="round" />
    </Svg>
  );
}

export function GalleryIcon({ color = '#FFF', size = 22 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Rect x="3" y="3" width="7.5" height="7.5" rx="2" stroke={color} strokeWidth="2" />
      <Rect x="13.5" y="3" width="7.5" height="7.5" rx="2" stroke={color} strokeWidth="2" />
      <Rect x="3" y="13.5" width="7.5" height="7.5" rx="2" stroke={color} strokeWidth="2" />
      <Rect x="13.5" y="13.5" width="7.5" height="7.5" rx="2" stroke={color} strokeWidth="2" />
    </Svg>
  );
}

export function BoltIcon({ color = '#FFF', size = 22 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M13 2L4.5 13H11.5L10.5 22L19.5 11H12.5L13 2Z" stroke={color} strokeWidth="2" strokeLinejoin="round" />
    </Svg>
  );
}

export function CameraIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M4 8.5C4 7.4 4.9 6.5 6 6.5H8.2L9.6 4.5H14.4L15.8 6.5H18C19.1 6.5 20 7.4 20 8.5V17.5C20 18.6 19.1 19.5 18 19.5H6C4.9 19.5 4 18.6 4 17.5V8.5Z" stroke={color} strokeWidth="2" strokeLinejoin="round" />
      <Circle cx="12" cy="13" r="3.2" stroke={color} strokeWidth="2" />
    </Svg>
  );
}

export function BellIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M18 15.5V10.5C18 7.2 15.3 4.5 12 4.5C8.7 4.5 6 7.2 6 10.5V15.5L4 17.5H20L18 15.5Z" stroke={color} strokeWidth="2" strokeLinejoin="round" />
      <Path d="M10 19.5C10.5 20.4 11.2 21 12 21C12.8 21 13.5 20.4 14 19.5" stroke={color} strokeWidth="2" strokeLinecap="round" />
    </Svg>
  );
}

export function SunIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Circle cx="12" cy="12" r="4" stroke={color} strokeWidth="2" />
      <Line x1="12" y1="2.5" x2="12" y2="5" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Line x1="12" y1="19" x2="12" y2="21.5" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Line x1="2.5" y1="12" x2="5" y2="12" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Line x1="19" y1="12" x2="21.5" y2="12" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Line x1="5.3" y1="5.3" x2="7.1" y2="7.1" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Line x1="16.9" y1="16.9" x2="18.7" y2="18.7" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Line x1="18.7" y1="5.3" x2="16.9" y2="7.1" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Line x1="7.1" y1="16.9" x2="5.3" y2="18.7" stroke={color} strokeWidth="2" strokeLinecap="round" />
    </Svg>
  );
}

export function SpeakerIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M4 9.5H8L13 5V19L8 14.5H4V9.5Z" stroke={color} strokeWidth="2" strokeLinejoin="round" />
      <Path d="M16.5 8.5C17.8 9.8 17.8 14.2 16.5 15.5" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Path d="M19.2 6.2C21.6 8.8 21.6 15.2 19.2 17.8" stroke={color} strokeWidth="2" strokeLinecap="round" />
    </Svg>
  );
}

export function LayersIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M12 3L3 8L12 13L21 8L12 3Z" stroke={color} strokeWidth="2" strokeLinejoin="round" />
      <Path d="M3 13L12 18L21 13" stroke={color} strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" />
      <Path d="M3 17.5L12 22L21 17.5" stroke={color} strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" />
    </Svg>
  );
}

export function WifiIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M3 9.5C8 4.8 16 4.8 21 9.5" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Path d="M6.5 13C9.5 10.2 14.5 10.2 17.5 13" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Path d="M10 16.5C11.1 15.5 12.9 15.5 14 16.5" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Circle cx="12" cy="19.5" r="1.2" fill={color} />
    </Svg>
  );
}

export function BluetoothIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M7 7L17 17L12 21V3L17 7L7 17" stroke={color} strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" />
    </Svg>
  );
}

export function SlidersIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Line x1="4" y1="7" x2="20" y2="7" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Circle cx="9" cy="7" r="2.2" fill={color} />
      <Line x1="4" y1="17" x2="20" y2="17" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Circle cx="15" cy="17" r="2.2" fill={color} />
    </Svg>
  );
}

export function SendIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M21 3L10 14" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Path d="M21 3L14.5 21L10 14L3 9.5L21 3Z" stroke={color} strokeWidth="2" strokeLinejoin="round" />
    </Svg>
  );
}

export function MoonIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M20 14.5A8 8 0 1 1 9.5 4A6.5 6.5 0 0 0 20 14.5Z" stroke={color} strokeWidth="2" strokeLinejoin="round" />
    </Svg>
  );
}

export function ChevronRight({ color = '#636366', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M9 6L15 12L9 18" stroke={color} strokeWidth="2.2" strokeLinecap="round" strokeLinejoin="round" />
    </Svg>
  );
}

export function CheckIcon({ color = '#000', size = 14 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M5 12.5L10 17.5L19 7" stroke={color} strokeWidth="2.6" strokeLinecap="round" strokeLinejoin="round" />
    </Svg>
  );
}

export function ShareIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M12 3V14" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Path d="M8 7L12 3L16 7" stroke={color} strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" />
      <Path d="M5 13V19C5 20.1 5.9 21 7 21H17C18.1 21 19 20.1 19 19V13" stroke={color} strokeWidth="2" strokeLinecap="round" />
    </Svg>
  );
}

export function RefreshIcon({ color = '#FFF', size = 16 }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24" fill="none">
      <Path d="M20 12A8 8 0 1 1 17.6 6.3" stroke={color} strokeWidth="2" strokeLinecap="round" />
      <Path d="M20 4V9H15" stroke={color} strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" />
    </Svg>
  );
}
