import React, {useState} from 'react';
import {
  Box,
  Center,
  Image,
  useColorModeValue,
  StatusBar,
  Text,
  VStack,
} from 'native-base';

import colors from 'styles/colors';
import {WIDTH, scale} from 'styles/spacing';
import logo from 'assets/icons/ic_name_logo.png';
import wedigitLogo from 'assets/icons/ic_wedigit.png';

const SplashScreen = ({navigation}: any) => {
  const [timePassed, setTimePassed] = useState(false);
  const bgColor = useColorModeValue(colors.darkBlack, colors.darkBlack);
  const textColor = useColorModeValue(
    colors.primaryTextWhite,
    colors.primaryTextWhite,
  );

  setTimeout(function () {
    setTimePassed(true);
  }, 5000);

  if (!timePassed) {
    return (
      <Box bg={bgColor} width="100%" height="100%">
        <StatusBar backgroundColor={bgColor} />
        <Center height="100%">
          <Image
            resizeMode="contain"
            width={WIDTH * 0.33}
            source={logo}
            alt="LOGO"
          />
        </Center>
        <Center
          width="100%"
          position="absolute"
          bottom="0"
          marginBottom={scale(24)}>
          <VStack alignItems="center">
            <Text
              fontFamily="Montserrat"
              lineHeight={scale(24)}
              fontWeight="600"
              fontStyle="normal"
              color={textColor}
              textTransform="uppercase"
              fontSize={scale(10)}>
              POWERED BY
            </Text>
            <Image
              w={scale(53)}
              h={scale(24)}
              resizeMode="contain"
              // source={wedigitLogo}
              alt="LOGO"
            />
          </VStack>
        </Center>
      </Box>
    );
  }
  navigation.navigate('Home');
  return null;
};

export default SplashScreen;
