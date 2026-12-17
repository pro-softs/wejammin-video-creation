import {FetchInstance} from 'utils/axios-instance';

const getUsers = async () => {
  const res = await FetchInstance.get('/users/maxlayers');
  return res || {};
};

export default getUsers;
