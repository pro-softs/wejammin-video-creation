import React from 'react';
import {
  Box,
  Container,
  HStack,
  StatusBar,
  Text,
  VStack,
  View,
} from 'native-base';
import colors from 'styles/colors';
import {scale} from 'styles/spacing';
import {ScrollView, StyleSheet} from 'react-native';
import Google from 'assets/icons/ic_google_login.svg';
import Apple from 'assets/icons/ic_apple_login.svg';

const Settings = ({ navigation }: any) => {
  return (
    <VStack h="100%" backgroundColor={colors.black}>
      <VStack h="100%" style={{paddingTop: scale(16)}}>
        <StatusBar hidden={false} />
        <Box
          p={scale(16)}
          roundedTop={scale(16)}
          bg={colors.black10}
          flexGrow={1}>
          <VStack flexGrow={0}>
            <HStack pb={scale(16)}>
              <Text style={[styles.settings, styles.doneTypo]}>SETTINGS</Text>
              <Text style={[styles.done, styles.doneTypo]} onPress={() => navigation.goBack()}>DONE</Text>
            </HStack>
          </VStack>
          <ScrollView style={{flex: 1}}>
            <VStack flex={1} h="100%" mt={scale(16)}>
                <View style={styles.signInToCollaborateWithOtParent}>
                <Text style={[styles.signInTo, styles.signInToFlexBox]}>
                    Sign in to collaborate with others.
                </Text>
                <View
                    style={[
                    styles.flatColorIconsgoogleParent,
                    styles.parentFlexBox,
                    ]}>
                    <Google style={{ marginRight: scale(4) }} width={scale(32)} height={scale(32)} />
                    <Text ml={scale(4)} style={styles.singInWith}>Sign in with Google</Text>
                </View>
                <View
                    style={[
                    styles.flatColorIconsgoogleParent,
                    styles.parentFlexBox,
                    ]}>
                    <Apple style={{ marginRight: scale(4) }} width={scale(32)} height={scale(32)} />
                    <Text style={styles.singInWith}>Sign in with Apple</Text>
                </View>
                </View>
                <View style={styles.subscriptionParent}>
                <Text style={styles.helpCentreTypo}>SUBSCRIPTION</Text>
                <View style={styles.frameGroup}>
                    <View style={styles.signInToCollaborateWithOtParent}>
                    <Text style={[styles.upgradeToWejammin, styles.youHave0Typo]}>
                        Upgrade to WeJammin Pro to get unlimited vibes, projects and
                        collaboration.
                    </Text>
                    <Text style={[styles.youHave0, styles.youHave0Typo]}>
                        You have 0 vibes left..
                    </Text>
                    </View>
                    <View style={styles.frameChild} />
                    <Text style={[styles.seePlans, styles.doneClr]}>
                    See Plans..
                    </Text>
                </View>
                </View>
                <View style={styles.subscriptionParent}>
                <Text style={[styles.helpCentre, styles.helpCentreTypo]}>
                    Help Centre
                </Text>
                <View style={styles.frameGroup}>
                    <Text style={[styles.upgradeToWejammin, styles.youHave0Typo]}>
                    Send Feedback
                    </Text>
                </View>
                </View>
                <View style={styles.subscriptionParent}>
                <Text style={[styles.helpCentre, styles.helpCentreTypo]}>
                    LEGAL
                </Text>
                <View style={styles.frameGroup}>
                    <Text style={[styles.upgradeToWejammin, styles.youHave0Typo]}>
                    Privacy
                    </Text>
                    <View style={styles.frameChild} />
                    <Text style={[styles.termsOfUse, styles.youHave0Typo]}>
                    Terms Of Use
                    </Text>
                </View>
                </View>
            </VStack>
          </ScrollView>
        </Box>
      </VStack>
    </VStack>
  );
};

const styles = StyleSheet.create({
  androidPosition: {
    width: 360,
    backgroundColor: '#1a1a1a',
    borderTopRightRadius: 16,
    borderTopLeftRadius: 16,
    left: 0,
    position: 'absolute',
  },
  androidSmall10ChildLayout: {
    height: 32,
    width: 32,
    overflow: 'hidden',
  },
  signInToFlexBox: {
    textAlign: 'left',
    color: '#f1f1f3',
  },
  parentFlexBox: {
    flexDirection: 'row',
    alignSelf: 'stretch',
  },
  youHave0Typo: {
    fontFamily: 'Poppins-Regular',
    textAlign: 'left',
    alignSelf: 'stretch',
  },
  doneClr: {
    color: '#f7ec59',
    fontSize: 14,
  },
  helpCentreTypo: {
    color: '#a6a6a6',
    fontFamily: 'Poppins-Regular',
    fontSize: scale(12),
    textAlign: 'left',
    fontWeight: '400',
    lineHeight: scale(24),
    alignSelf: 'stretch',
  },
  androidSmall10Child: {
    top: 24,
    left: 296,
    borderRadius: 144,
    overflow: 'hidden',
    position: 'absolute',
  },
  signInTo: {
    fontWeight: '500',
    fontFamily: 'Poppins-Medium',
    lineHeight: scale(24),
    fontSize: scale(14),
    textAlign: 'left',
    alignSelf: 'stretch',
  },
  flatColorIconsgoogle: {
    overflow: 'hidden',
  },
  singInWith: {
    fontWeight: '600',
    fontFamily: 'Poppins-SemiBold',
    color: '#1a1a1a',
    textAlign: 'center',
    marginLeft: 4,
    lineHeight: 32,
    fontSize: 14,
  },
  flatColorIconsgoogleParent: {
    borderRadius: scale(120),
    backgroundColor: '#f7f7f8',
    alignItems: 'center',
    justifyContent: 'center',
    paddingHorizontal: scale(40),
    paddingVertical: scale(8),
    marginTop: scale(16),
    overflow: 'hidden',
  },
  signInToCollaborateWithOtParent: {
    alignSelf: 'stretch',
  },
  upgradeToWejammin: {
    color: '#f1f1f3',
    fontFamily: 'Poppins-Regular',
    lineHeight: 24,
    fontSize: 14,
  },
  youHave0: {
    lineHeight: 16,
    color: '#ff8d3b',
    marginTop: 8,
    fontSize: 12,
    fontFamily: 'Poppins-Regular',
  },
  frameChild: {
    backgroundColor: 'rgba(255, 255, 255, 0.08)',
    height: 1,
    marginTop: 16,
    alignSelf: 'stretch',
    overflow: 'hidden',
  },
  seePlans: {
    fontFamily: 'Poppins-Regular',
    textAlign: 'left',
    alignSelf: 'stretch',
    marginTop: 16,
    lineHeight: 24,
  },
  frameGroup: {
    borderRadius: scale(8),
    backgroundColor: '#0f0f0f',
    borderStyle: 'solid',
    borderColor: 'rgba(255, 255, 255, 0.08)',
    borderWidth: 1,
    marginTop: scale(4),
    padding: scale(16),
    alignSelf: 'stretch',
    overflow: 'hidden',
  },
  subscriptionParent: {
    marginTop: scale(16),
    alignSelf: 'stretch',
  },
  helpCentre: {
    textTransform: 'uppercase',
  },
  termsOfUse: {
    marginTop: 16,
    color: '#f1f1f3',
    fontFamily: 'Poppins-Regular',
    lineHeight: 24,
    fontSize: 14,
  },
  frameParent: {
    top: 80,
    left: 16,
    width: 328,
    position: 'absolute',
  },
  androidSmall10Inner: {
    top: 0,
    padding: 16,
  },
  androidSmall10: {
    bottom: 0,
  },
  androidSmall1: {
    backgroundColor: '#1A1A1A',
    width: '100%',
    height: '100%',
  },
  done: {
    textAlign: 'right',
    color: '#f7ec59',
    fontSize: scale(14),
  },
  doneTypo: {
    fontFamily: 'Poppins-Bold',
    fontWeight: '700',
    lineHeight: scale(32),
    flexGrow: 1,
  },
  settings: {
    fontSize: scale(16),
    textAlign: 'left',
    color: '#f1f1f3',
  },
});

export default Settings;
