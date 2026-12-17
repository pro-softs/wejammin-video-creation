import * as React from 'react';
import {Image, StyleSheet, Text, View, TouchableHighlight} from 'react-native';
import LinearGradient from 'react-native-linear-gradient';
import {FontFamily, FontSize, Color, Border, Padding} from './HomeStyles';
import {scale} from 'styles/spacing';

const Home = ({navigation}: any) => {
  return (
    <View style={styles.androidSmall1}>
      <View style={styles.frameParent}>
        <TouchableHighlight onPress={() => navigation.navigate('Create')}>
          <View style={[styles.buttonParent, styles.buttonFlexBox]}>
            <View style={[styles.button, styles.buttonLayout]}>
              <Image
                style={styles.heroiconsMiniplus}
                resizeMode="cover"
                source={require('../../assets/images/plus.png')}
              />
            </View>
            <Text style={[styles.createNewJam, styles.jamTypo]}>
              Create New Jam
            </Text>
          </View>
        </TouchableHighlight>
        <View style={styles.frameWrapper}>
          <View style={[styles.frameGroup, styles.frameGroupBg]}>
            <LinearGradient
              style={styles.frameContainer}
              locations={[0, 1]}
              colors={['#f7ec59', '#fed43c']}
              useAngle={true}
              angle={89.98}>
              <Image
                style={styles.frameChild}
                resizeMode="cover"
                source={require('../../assets/images/play_btn.png')}
              />
            </LinearGradient>
            <View style={styles.frameView}>
              <View style={styles.sampleJamParent}>
                <Text style={[styles.sampleJam, styles.jamsFlexBox]}>
                  Sample Jam
                </Text>
                <Image
                  style={[styles.frameItem, styles.buttonLayout]}
                  resizeMode="cover"
                  source={require('../../assets/images/options_btn.png')}
                />
              </View>
              <Text style={styles.lastEdited25}>Last edited: 25 Jan 2024</Text>
            </View>
          </View>
        </View>
      </View>
      <View style={[styles.topBarhome, styles.frameGroupBg]}>
        <View style={[styles.jamsParent, styles.buttonFlexBox1]}>
          <Text style={[styles.jams, styles.jamsFlexBox]}>JAMS</Text>
          <View style={styles.frameParent1}>
            <Image
              style={styles.frameLayout}
              resizeMode="cover"
              source={require('../../assets/images/log_in_btn.png')}
            />
            <TouchableHighlight onPress={() => navigation.navigate('Settings')}>
              <View>
                <Image
                  style={[styles.frameIcon, styles.frameLayout]}
                  resizeMode="cover"
                  source={require('../../assets/images/settings_btn.png')}
                />
              </View>
            </TouchableHighlight>
          </View>
        </View>
      </View>
      <Image
        style={styles.androidSmall1Child}
        resizeMode="cover"
        source={require('../../assets/images/invite_btn.png')}
      />
    </View>
  );
};

const styles = StyleSheet.create({
  buttonFlexBox: {
    justifyContent: 'center',
    alignItems: 'center',
    flexDirection: 'row',
  },
  buttonLayout: {
    height: 24,
    width: 24,
  },
  jamsTypo: {
    fontWeight: '700',
    lineHeight: 32,
  },
  jamTypo: {
    fontFamily: FontFamily.poppinsSemiBold,
    fontWeight: '600',
    fontSize: FontSize.size_sm,
  },
  frameGroupBg: {
    backgroundColor: Color.blackShades06,
    overflow: 'hidden',
  },
  jamsFlexBox: {
    color: Color.greayShades95,
    textAlign: 'left',
    flex: 1,
  },
  buttonFlexBox1: {
    alignItems: 'center',
    flexDirection: 'row',
  },
  frameLayout: {
    borderRadius: Border.br_125xl,
    height: 40,
    width: 40,
    overflow: 'hidden',
  },
  heroiconsMiniplus: {
    width: scale(20),
    height: scale(20),
    display: 'flex',
    justifyContent: 'center',
    alignItems: 'center',
  },
  convert: {
    fontFamily: FontFamily.muktaBold,
    color: '#fff',
    display: 'none',
    marginLeft: 8,
    textAlign: 'left',
    fontSize: FontSize.size_sm,
    fontWeight: '700',
  },
  button1: {
    borderRadius: 104,
    backgroundColor: Color.colorGray_100,
    paddingHorizontal: Padding.p_base,
    paddingVertical: 12,
    alignSelf: 'stretch',
    flex: 1,
  },
  button: {
    alignItems: 'center',
    flexDirection: 'row',
  },
  createNewJam: {
    color: Color.colorGray_100,
    textAlign: 'center',
    marginLeft: 12,
    lineHeight: 32,
    fontWeight: '600',
  },
  buttonParent: {
    backgroundColor: Color.greayShades97,
    paddingHorizontal: 40,
    paddingVertical: 8,
    width: 312,
    borderRadius: Border.br_101xl,
    justifyContent: 'center',
    overflow: 'hidden',
  },
  frameChild: {
    marginTop: -20,
    marginLeft: -20,
    top: '50%',
    left: '50%',
    height: 40,
    width: 40,
    borderRadius: Border.br_101xl,
    position: 'absolute',
    overflow: 'hidden',
  },
  frameContainer: {
    width: 104,
    height: 96,
    backgroundColor: Color.blackShades06,
    overflow: 'hidden',
  },
  sampleJam: {
    lineHeight: 24,
    fontFamily: FontFamily.poppinsSemiBold,
    fontWeight: '600',
    fontSize: FontSize.size_sm,
  },
  frameItem: {
    borderRadius: 32,
    marginLeft: 16,
    overflow: 'hidden',
  },
  sampleJamParent: {
    alignSelf: 'stretch',
    flexDirection: 'row',
  },
  lastEdited25: {
    fontSize: 12,
    lineHeight: 16,
    fontFamily: FontFamily.poppinsRegular,
    color: Color.greayShades65,
    marginTop: 24,
    textAlign: 'left',
    alignSelf: 'stretch',
  },
  frameView: {
    marginLeft: 16,
    flex: 1,
  },
  frameGroup: {
    borderRadius: 8,
    borderStyle: 'solid',
    borderColor: 'rgba(255, 255, 255, 0.08)',
    borderWidth: 1,
    paddingRight: Padding.p_base,
    alignItems: 'center',
    flexDirection: 'row',
    width: 312,
  },
  frameWrapper: {
    marginTop: 24,
  },
  frameParent: {
    top: 96,
    left: 24,
    position: 'absolute',
  },
  jams: {
    fontSize: FontSize.size_base,
    fontFamily: FontFamily.poppinsBold,
    fontWeight: '700',
    lineHeight: 32,
  },
  frameIcon: {
    marginLeft: 16,
  },
  frameParent1: {
    marginLeft: 24,
    flexDirection: 'row',
  },
  jamsParent: {
    alignSelf: 'stretch',
  },
  topBarhome: {
    top: 0,
    left: 0,
    width: 360,
    paddingHorizontal: Padding.p_5xl,
    paddingVertical: Padding.p_base,
    position: 'absolute',
  },
  androidSmall1Child: {
    bottom: 24,
    left: 270,
    borderRadius: 88,
    width: 64,
    height: 64,
    position: 'absolute',
    overflow: 'hidden',
  },
  androidSmall1: {
    backgroundColor: '#000',
    width: '100%',
    height: 640,
    overflow: 'hidden',
    flex: 1,
  },
});

export default Home;
