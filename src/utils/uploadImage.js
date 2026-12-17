// import {launchCamera, launchImageLibrary} from "react-native-image-picker";
import DocumentPicker from 'react-native-document-picker';
import ImagePicker from 'react-native-image-crop-picker';
import {Platform} from 'react-native';

// import { format } from "date-fns";

export const selectImage = (dataFunction, field) => {
  ImagePicker.openPicker({
    width: 300,
    height: 400,
    cropperCircleOverlay: true,
    cropping: false,
  }).then(response => {
    if (response.didCancel) {
      //   uploadRef.close();
      // Alert.alert("You did not select any image");
    } else if (response.error) {
      console.log('ImagePicker Error: ', response.error);
    } else if (response.customButton) {
      console.log('User tapped custom button: ', response.customButton);
    } else {
      let source = {
        uri: response.path,
        name: response.filename
          ? response.filename
          : response.path.substr(response.path.lastIndexOf('/') + 1),
        type: response.mime,
      };

      if (source) {
        let cleanUri =
          Platform.OS === 'ios'
            ? response.path.replace('file:/', '')
            : response.path;
        source.uri = cleanUri;
        console.log(source, 'ss');
        dataFunction(prev => {
          const data = {...prev};
          data[field] = source;

          return data;
        });
        // handleDoc({type: 'image', file: source});
      }
    }
  });

  launchImageLibrary({}, response => {});
  //   The producing code (this may take some time)

  if (source) {
    formData.append('file', source);
    resolve(source);
  } else {
    reject('Error');
  }
};
export const showCamera = (handleDoc, uploadRef) => {
  let options = {
    storageOptions: {
      skipBackup: true,
      path: 'images',
    },
  };

  ImagePicker.openCamera({
    cropperCircleOverlay: true,
    cropping: true,
  }).then(response => {
    if (response.didCancel) {
      console.log('User cancelled image picker');
    } else if (response.error) {
      console.log('ImagePicker Error: ', response.error);
    } else if (response.customButton) {
      console.log('User tapped custom button: ', response.customButton);
      alert(response.customButton);
    } else {
      let source = {
        uri: response.path,
        name: response.filename
          ? response.filename
          : response.path.substr(response.path.lastIndexOf('/') + 1),
        type: response.mime,
      };

      if (source) {
        let cleanUri =
          Platform.OS === 'ios'
            ? response.path.replace('file:/', '')
            : response.path;
        source.uri = cleanUri;

        handleDoc({type: 'image', file: source});
        if (uploadRef) {
          uploadRef.close();
        }
      }
    }
  });
};

export const pickFile = async () => {
  // let formData = new FormData();
  try {
    const res = await DocumentPicker.pick({
      type: [DocumentPicker.types.pdf],
    });

    let source = {
      uri: res.uri,
      name: res.name ? res.name : res.uri.substr(res.uri.lastIndexOf('/') + 1),
      type: res.type,
    };

    if (source) {
      let cleanUri =
        Platform.OS === 'ios' ? res.uri.replace('file:/', '') : res.uri;
      source.uri = cleanUri;
    }

    return source;
  } catch (err) {
    if (DocumentPicker.isCancel(err)) {
      // User cancelled the picker, exit any dialogs or menus and move on
    } else {
      throw err;
    }
  }
};

