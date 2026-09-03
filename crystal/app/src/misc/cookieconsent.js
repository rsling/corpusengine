const {Auth} = require('core/Auth.js')
const {UserDataStore} = require('core/UserDataStore.js')

class CookieConsentClass{
   constructor(){
      Dispatcher.on("AUTH_LOGIN", this._initCookieConsent.bind(this))
      Dispatcher.on("AUTH_ANONYMOUS_LOGIN", this._initCookieConsent.bind(this))
   }

   _initCookieConsent(){
      if(Auth.isFullAccount()){
         let originalGetCookie = window.SkE_CookieConsent._getCookie.bind(window.SkE_CookieConsent)
         let originalSaveCookies = window.SkE_CookieConsent._saveCookies.bind(window.SkE_CookieConsent)
         window.SkE_CookieConsent._getCookie = function(cookieName){
             if(UserDataStore.data.global.cookieSettings && UserDataStore.data.global.cookieSettings[cookieName]){
                 return UserDataStore.data.global.cookieSettings[cookieName]
             }
             return originalGetCookie(cookieName)
         }
         window.SkE_CookieConsent._saveCookies = function(cookies){
             let cookieSettings = Object.assign({}, UserDataStore.data.global.cookieSettings, cookies)
             UserDataStore.saveGlobalData({
                 cookieSettings: cookieSettings
             })
             originalSaveCookies(cookieSettings)
         }
         window.SkE_CookieConsent._refreshSavedCookies = function(){
             let cookiesToSave = {};
             ["ske_cookieSettingsSaved", "ske_cookieSetting_analytics", "ske_cookieSetting_marketing"].forEach(cookieName => {
                 let cookieValue = this._getCookie(cookieName)
                 if(cookieValue !== ""){
                     cookiesToSave[cookieName] = cookieValue
                 }
             })
             if(Object.keys(cookiesToSave).length){
                 originalSaveCookies(cookiesToSave)
             }
         }
         if(UserDataStore.data.globalLoaded){
             window.SkE_CookieConsent.run()
         } else {
             UserDataStore.one("globalChange", () => {
                 window.SkE_CookieConsent.run()
             })
         }
      } else {
         window.SkE_CookieConsent.run()
      }
   }
}

let cookieConsent = new CookieConsentClass()

