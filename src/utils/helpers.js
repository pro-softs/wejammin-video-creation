import AsyncStorage from '@react-native-community/async-storage';

export const getString = async key => {
  try {
    const string = await AsyncStorage.getItem(key);
    //console.log('got string');
    return string;
  } catch (e) {
    //console.log('there was an error', e);
  }

  //console.log('Done. got string')
};

export const setString = async (key, value) => {
  try {
    await AsyncStorage.setItem(key, value);
    //console.log('string is set', value);
  } catch (e) {
    //console.log('error saving value', e);
    return false;
  }

  //console.log('Done. String set');
};

export const removeString = async key => {
  try {
    await AsyncStorage.removeItem(key);
  } catch (e) {
    //console.log('remove key error');
    //
  }

  //console.log('Done.')
};

export const msToTime = (duration) => {
  var seconds = Math.floor((duration / 1000) % 60),
  minutes = Math.floor((duration / (1000 * 60)) % 60),
  hours = Math.floor((duration / (1000 * 60 * 60)) % 24);

  hours = (hours < 10) ? "0" + hours : hours;
  minutes = (minutes < 10) ? "0" + minutes : minutes;
  seconds = (seconds < 10) ? "0" + seconds : seconds;

  return minutes + ":" + seconds;
}