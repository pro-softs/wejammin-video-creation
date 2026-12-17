import {useAppState} from '@contexts/appContext';
import axios from 'axios';

const {token} = useAppState();
export const FetchInstance = axios.create({
  baseURL: 'https://api-develop.wedigit.tech/v1/',
  timeout: 1000,
  headers: {Token: token},
});
