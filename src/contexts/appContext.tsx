import * as React from 'react';

import {AppStateDispatchType, AppStateType} from 'types/state';

export const AppStateContexts = React.createContext<AppStateType | undefined>(
  undefined,
);
export const AppStateDispatchContext = React.createContext<
  AppStateDispatchType | undefined
>(undefined);

function useAppState(): AppStateType {
  const context = React.useContext(AppStateContexts);
  if (context === undefined) {
    throw new Error('uuseApp ');
  }
  return context;
}

function useAppStateDispatch(): AppStateDispatchType {
  const context = React.useContext(AppStateDispatchContext);
  if (context === undefined) {
    throw new Error('useApp');
  }
  return context;
}
export {useAppState, useAppStateDispatch};
