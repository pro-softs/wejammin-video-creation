/**
 * Sample React Native App
 * https://github.com/facebook/react-native
 *
 * Generated with the TypeScript template
 * https://github.com/react-native-community/react-native-template-typescript
 *
 * @format
 */

import React from 'react';
import {
  Text,
  HStack,
  Switch,
  useColorMode,
  NativeBaseProvider,
  extendTheme,
} from 'native-base';
import { createNativeStackNavigator } from '@react-navigation/native-stack';
import { NavigationContainer } from '@react-navigation/native';
import SplashScreen from 'screens/splash/Splash';
import Studio from 'screens/creation/Studio';
import LyricsWriter from 'screens/creation/LyricsWriter';
import { enableScreens } from 'react-native-screens';
import Home from 'screens/home/Home';
import Settings from 'screens/settings/Settings';
enableScreens(false);

// Color Switch Component
function ToggleDarkMode() {
  const { colorMode, toggleColorMode } = useColorMode();
  return (
    <HStack space={2} alignItems="center">
      <Text>Dark</Text>
      <Switch
        isChecked={colorMode === 'light'}
        onToggle={toggleColorMode}
        aria-label={
          colorMode === 'light' ? 'switch to dark mode' : 'switch to light mode'
        }
      />
      <Text>Light</Text>
    </HStack>
  );
}

const theme = extendTheme({
  fontConfig: {
    Montserrat: {
      400: {
        normal: 'Montserrat-Regular',
        bold: 'Montserrat-Regular',
      },
      600: {
        normal: 'Montserrat-SemiBold',
        bold: 'Montserrat-SemiBold',
      },
      800: {
        normal: 'Montserrat-ExtraBold',
        bold: 'Montserrat-ExtraBold',
      },
    },
    Poppins: {
      400: {
        normal: 'Poppins-Regular',
        bold: 'Poppins-Regular',
      },
      600: {
        normal: 'Poppins-SemiBold',
        bold: 'Poppins-SemiBold',
      },
      800: {
        normal: 'Poppins-ExtraBold',
        bold: 'Poppins-ExtraBold',
      },
    },
  },
  fonts: {
    Montserrat: 'Montserrat',
    Poppins: 'Poppins',
  },
  components: {
    Text: {
      baseStyle: {
        color: 'white',
      },
      defaultProps: {
        size: 'lg',
      },
      sizes: {
        xl: {
          fontSize: '64px',
        },
        lg: {
          fontSize: '32px',
        },
        md: {
          fontSize: '16px',
        },
        sm: {
          fontSize: '12px',
        },
      },
    },
  },
});

const Stack = createNativeStackNavigator();

const config = {
  dependencies: {
    'linear-gradient': require('react-native-linear-gradient').default,
  },
};

const App = () => {
  return (
    <NativeBaseProvider theme={theme} config={config}>
      <NavigationContainer>
        <Stack.Navigator>
          <Stack.Screen
            name="Splash"
            component={SplashScreen}
            options={{ headerShown: false }}
          />
          <Stack.Screen
            name="Home"
            component={Home}
            options={{ headerShown: false }}
          />
          <Stack.Screen
            name="Create"
            component={Studio}
            options={{ headerShown: false }}
          />
          <Stack.Screen
            name="Lyrics"
            component={LyricsWriter}
            options={{ headerShown: false, presentation: 'fullScreenModal' }}
          />
          <Stack.Screen
            name="Settings"
            component={Settings}
            options={{ headerShown: false }}      
          />
        </Stack.Navigator>
      </NavigationContainer>
    </NativeBaseProvider>
  );
};
export default App;
