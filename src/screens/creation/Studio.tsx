import React, {useEffect, useState} from 'react';
import {NativeModules, StyleSheet, TouchableOpacity} from 'react-native';
import {
  HStack,
  VStack,
  useColorModeValue,
  Text,
  Box,
  StatusBar,
  View,
  ZStack,
} from 'native-base';
import Beat from 'assets/icons/ic_beats.svg';
import VoiceFx from 'assets/icons/ic_voice_fx.svg';
import Record from 'assets/icons/ic_record.svg';
import RecordStop from 'assets/icons/ic_record_stop.svg';
import Close from 'assets/icons/ic_close.svg';
import Plugin from 'assets/icons/ic_plugin.svg';
import Play from 'assets/icons/ic_play.svg';
import Reset from 'assets/icons/ic_reset.svg';
import Waves from 'assets/images/waveform.svg';

import colors from 'styles/colors';
import {scale} from 'styles/spacing';
import { msToTime } from 'utils/helpers';

const STATES = {
  PRE_RECORDING: 'pre-recording',
  RECORDING: 'recording',
  PLAYING: 'playing',
  NONE: 'none',
};
const { WejamminAudio } = NativeModules;

const Studio = ({ navigation }: any) => {
  const [lyricsText, setLyricsText] = useState(
    'Tap to use notepad..',
  );
  const [curTime, setCurTime] = useState(0);
  const [counting, setCounting] = useState(4);
  const [isLyricsAdded, setIsLyricsAdded] = useState(false);
  const [curState, setCurState] = useState(STATES.NONE);
  const [maxTime, setMaxTime] = useState(5 * 60 * 1000);

  const handleOpenLyricsWriter = () => {
    // navigation.navigate('Lyrics', {
    //   lyricsText,
    // });
  };

  const handleRecordPressed = () => {
    switch(curState) {
      case STATES.RECORDING:
        setCurState(STATES.NONE);
        break;
      default:
        setCurState(STATES.PRE_RECORDING);
    }
  };

  useEffect(() => {
    if(curState === STATES.PRE_RECORDING) {
      if(counting > 0 && curState === STATES.PRE_RECORDING) {
        setTimeout(() => {
          setCounting(count => count - 1);
        }, 1000);
      } else {
        setCurState(STATES.RECORDING);
        setCounting(-1);
      }
    }
  }, [
    counting
  ]);

  useEffect(() => {
    if(curState === STATES.PRE_RECORDING) setCounting(3);
  }, [curState]);

  useEffect(() => {
    WejamminAudio.initializeEngine(44100.0);
    console.log('weja');
  }, []);

  const textColorPlaceholder = useColorModeValue(
    colors.black30,
    colors.black30,
  );
  const textColorLyrics = useColorModeValue(colors.white, colors.white);

  const BottomTabLayout = () => {
    const labelColor = useColorModeValue(
      colors.white,
      colors.white,
    );
  
    return (
      <HStack
        w="100%"
        alignItems="center"
        style={{ paddingVertical: scale(16), gap: scale(8) }}
        justifyContent="space-between">
        <VStack alignItems="center" flexGrow="1">
          <VoiceFx width={scale(24)} height={scale(24)} />
          <Text
            fontFamily="Poppins"
            lineHeight={scale(16)}
            fontWeight="400"
            fontStyle="normal"
            mt={scale(4)}
            color={labelColor}
            fontSize={scale(12)}>
             fx
          </Text>
        </VStack>
        <VStack alignItems="center" flexGrow="1">
          <Reset />
        </VStack>
        <VStack alignItems="center" flexGrow="1">
          <TouchableOpacity onPress={handleRecordPressed}>
            {curState === STATES.RECORDING ? <RecordStop width={scale(64)} height={scale(64)} /> : <Record width={scale(64)} height={scale(64)} />}
          </TouchableOpacity>
        </VStack>
        <VStack alignItems="center" flexGrow="1">
          <Play />
        </VStack>
        <VStack alignItems="center" flexGrow="1">
          <Beat width={scale(24)} height={scale(24)} />
          <Text
            fontFamily="Poppins"
            lineHeight={scale(16)}
            fontWeight="400"
            fontStyle="normal"
            mt={scale(4)}
            color={labelColor}
            textTransform="uppercase"
            fontSize={scale(12)}>
            beats
          </Text>
        </VStack>
      </HStack>
    );
  };
  
  const WaveFormLayout = () => {
    return (
      <View alignSelf="start" style={{ width: '100%', height: scale(32), borderRadius:  scale(8), borderColor:'rgba(26, 123, 236, 0.20)', borderWidth: scale(1), borderStyle: 'solid', backgroundColor: 'rgba(26, 123, 236, 0.10)'}}>
        <View style={{ zIndex: 2, width: scale(1),backgroundColor: colors.white, position: 'absolute', top: 0, bottom: 0, margin: 'auto', left: 0 }} />
        <Waves width="100%" />
      </View>
    )
  };

  const FullScreenCounterLayout = () => {
    return (
      <View display="flex" justifyContent="center" alignItems="center" flexGrow={1} h="100%" w="100%" bgColor="rgba(0, 0, 0, 0.64)">
        <Text style={[styles.counter]}>{counting}</Text>
      </View>
    );
  };

  return (
    <ZStack flexGrow={1}>
      <VStack h="100%" flexGrow={1} style={{ paddingHorizontal: scale(24) }} bg={colors.black}>
        <StatusBar hidden />
        <VStack flexGrow={1}>
          <HStack style={{ paddingVertical: scale(16) }} justifyContent="space-between">
            <TouchableOpacity style={{ height: scale(32), alignItems: 'center', justifyContent: 'center', width: scale(32), borderRadius: scale(144), backgroundColor: colors.black08 }} onPress={() => navigation.goBack()}>
              <Close />
            </TouchableOpacity>
            <TouchableOpacity style={{ height: scale(32), alignItems: 'center', justifyContent: 'center', width: scale(32), borderRadius: scale(144), backgroundColor: colors.black08 }} onPress={() => navigation.goBack()}>
              <Plugin />
            </TouchableOpacity>
          </HStack>
          <Box py={scale(24)} flexGrow={1}>
            <Text
              fontFamily="Poppins"
              lineHeight={scale(32)}
              fontWeight="400"
              fontStyle="normal"
              onPress={() => handleOpenLyricsWriter()}
              color={isLyricsAdded ? textColorLyrics : textColorPlaceholder}
              fontSize={scale(20)}
              flexGrow={1}>
              {lyricsText}
            </Text>
          </Box>
        </VStack>
        <VStack alignItems="flex-end" style={{ gap: scale(8) }}>
          <HStack width={scale(90)} alignItems="center" justifyContent="center" style={{ borderRadius: scale(72), gap: scale(4), paddingHorizontal: scale(16), backgroundColor: colors.black06  }}>
            <View h={scale(8)} w={scale(8)} borderRadius={scale(16)} backgroundColor="red.500" />
            <Text style={[styles.smallText]}>{msToTime(curTime)}</Text>
          </HStack>
          <WaveFormLayout />
          <BottomTabLayout />
        </VStack>
      </VStack>
     {curState === STATES.PRE_RECORDING && <FullScreenCounterLayout />}
    </ZStack>
  );
};

const styles = StyleSheet.create({
  smallText: {
    color: colors.black65,
    fontFamily: "Mukta",
    fontSize: scale(12),
    fontStyle: "normal",
    fontWeight: "400",
    lineHeight: scale(24),
  },
  counter: {
    color: colors.grey95,
    fontFamily: "Poppins-ExtraBold",
    fontSize: scale(40),
    fontStyle: "normal",
    fontWeight: "800",
    lineHeight: scale(88),
  },
});

export default Studio;
