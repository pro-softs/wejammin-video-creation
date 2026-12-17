import React from 'react';
import {
  HStack,
  VStack,
  useColorModeValue,
  Text,
  Box,
  TextArea,
  Button,
} from 'native-base';

import Dice from 'assets/icons/ic_dice.svg';

import colors from 'styles/colors';
import {scaledInPx} from 'styles/spacing';

const BottomTabLayout = ({navigation}: any) => {
  const textColor = useColorModeValue(colors.white, colors.white);

  return (
    <HStack
      w="100%"
      h={scaledInPx(56)}
      alignItems="center"
      justifyContent="flex-start"
      p={scaledInPx(16)}>
      <Box
        h={scaledInPx(32)}
        p={scaledInPx(2)}
        rounded="full"
        bg={{
          linearGradient: {
            colors: [colors.greenish1, colors.greenish2],
            start: [0, 0],
            end: [1, 0],
          },
        }}>
        <Button
          height="100%"
          bg={colors.black}
          rounded="full"
          colorScheme="secondary">
          <HStack alignItems="center" justifyContent="center">
            <Dice />
            <Text
              fontFamily="Poppins"
              lineHeight={scaledInPx(24)}
              fontWeight="600"
              fontStyle="normal"
              color={textColor}
              ml={scaledInPx(8)}
              textTransform="uppercase"
              fontSize={scaledInPx(12)}>
              Get Inspiration
            </Text>
          </HStack>
        </Button>
      </Box>
    </HStack>
  );
};

const TopTabLayout = () => {
  const textColor = useColorModeValue(colors.white, colors.white);

  return (
    <HStack
      pt={scaledInPx(20)}
      pb={scaledInPx(20)}
      pl={scaledInPx(16)}
      pr={scaledInPx(16)}
      w="100%"
      h={scaledInPx(64)}
      alignItems="center"
      justifyContent="space-between">
      <Text
        fontFamily="Poppins"
        lineHeight={scaledInPx(24)}
        fontWeight="600"
        fontStyle="normal"
        color={textColor}
        textTransform="uppercase"
        fontSize={scaledInPx(12)}>
        clear all
      </Text>
      <Text
        fontFamily="Poppins"
        lineHeight={scaledInPx(24)}
        fontWeight="600"
        fontStyle="normal"
        color={textColor}
        textTransform="uppercase"
        fontSize={scaledInPx(12)}>
        done
      </Text>
    </HStack>
  );
};

const LyricsWriter = ({lyricsText, setLyricsText, setIsLyricsAdded}: any) => {
  const bgColor = useColorModeValue(colors.darkBlack, colors.darkBlack);
  const textColorPlaceholder = useColorModeValue(
    colors.whiteLight,
    colors.whiteLight,
  );
  const textColorLyrics = useColorModeValue(colors.white, colors.white);

  const handleTextChange = (text = '') => {
    setIsLyricsAdded(text !== '');
    setLyricsText(text);
  };

  return (
    <VStack bg={bgColor} h="100%">
      <Box
        roundedBottom={scaledInPx(8)}
        bg={{
          linearGradient: {
            colors: [colors.bluish1, colors.bluish2],
          },
        }}
        flexGrow={1}>
        <VStack flexGrow={1}>
          <TopTabLayout />
          <Box p={scaledInPx(16)}>
            <TextArea
              value={lyricsText}
              onChange={e => handleTextChange(e.currentTarget.value)} // for web
              onChangeText={text => handleTextChange(text)}
              placeholder="Write notes, ideas and rhymes.."
              placeholderTextColor={textColorPlaceholder}
              fontFamily="Montserrat"
              p={0}
              lineHeight={scaledInPx(32)}
              fontWeight="600"
              variant="unstyled"
              fontStyle="normal"
              color={textColorLyrics}
              fontSize={scaledInPx(16)}
              flexGrow={1} autoCompleteType={undefined}           
              />
          </Box>
        </VStack>
      </Box>
      <BottomTabLayout bgColor={bgColor} />
    </VStack>
  );
};

export default LyricsWriter;
