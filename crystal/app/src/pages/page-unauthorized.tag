<page-unauthorized class="page-unauthorized">
    <div class="backgroundOverlay background-color-blue-600"></div>
    <div class="contentWrapper">
        <div class="flex">
            <img class="logo"
                    src="{window.config.CDN_URL_PREFIX}images/logo_white_300_uk.png" alt="Sketch engine">

            <span id="languageMenu"
                    class="dropdown-trigger white-text material-clickable"
                    data-target="language_menu">{language.label}</span>
        </div>
        <ul id="language_menu"
                class="dropdown-content">
            <li each={lang in languageList}
                    onclick={onLanguageChange}>
                <span>{lang.label}</span>
            </li>
        </ul>
        <div class="card">
            <div class="card-content">
                <div if={!showRegistration}>
                    <h4>
                        {_("pleaseLogIn")}
                    </h4>
                    <br>
                    <div class="center">
                        <button type="button" 
                                class="btnLogIn btn btn-primary"
                                onclick={onLoginClick}>
                            {_("logIn")}
                        </button>
                        <br><br>
                        <div if={window.config.URL_REGISTER_NEW_USER}>
                            <span class="grey-text">{_("noAccount")}</span>
                            <button type="button" class="button_reset link blue-text cursor-pointer" onclick={onShowRegistrationClick}>{_("signUpNow")}</button>
                        </div>
                    </div>
                </div>

                <div if={showRegistration}>
                    <virtual if={!requestSent}>
                        <h4>
                            {_("registration")}
                        </h4>
                        <div class="grey-text">
                            {_("registrationDesc")}
                        </div>
                        <div class="columnForm">
                            <div class="row">
                                <label class="col m5 s12 required">{_("fullName")}*</label>
                                <span class="col m7 s12">
                                    <ui-input ref="fullname"
                                            size=15
                                            validate=1
                                            required=1
                                            maxlength=30
                                            on-input={onInput}
                                            name="fullname"></ui-input>
                                </span>
                            </div>
                            <div class="row">
                                <label class="col m5 s12 required">{_("username")}*</label>
                                <span class="col m7 s12">
                                    <ui-input ref="username"
                                            size=15
                                            validate=1
                                            required=1
                                            maxlength=50
                                            pattern="^[A-Za-z][A-Za-z0-9_.]*$"
                                            pattern-mismatch-message={_("invalidUsername")}
                                            on-input={onInput}
                                            name="username"></ui-input>
                                </span>
                            </div>
                            <div class="row">
                                <label class="col m5 s12 required">{_("password")}*</label>
                                <span class="col m7 s12">
                                    <ui-input ref="password"
                                            type="password"
                                            autocomplete="new-password"
                                            size=15
                                            validate=1
                                            required=1
                                            maxlength=30
                                            on-input={onPasswordInput}
                                            name="password"></ui-input>
                                </span>
                            </div>
                            <div class="row">
                                <label class="col m5 s12 required">{_("confirmPassword")}*</label>
                                <span class="col m7 s12">
                                    <ui-input ref="password2"
                                            type="password"
                                            autocomplete="new-password"
                                            size=15
                                            validate=1
                                            required=1
                                            maxlength=30
                                            on-input={onPasswordInput}
                                            name="password2"></ui-input>
                                    <span id="passwordInvalidWarning"
                                            class="red-text"
                                            style="display: none;">
                                        {_("passwordsNotSame")}
                                    </span>
                                </span>
                            </div>
                            <div class="row">
                                <label class="col m5 s12 required">{_("email")}*</label>
                                <span class="col m7 s12">
                                    <ui-input ref="mail"
                                            size=15
                                            validate=1
                                            required=1
                                            maxlength=50
                                            on-input={onMailInput}
                                            name="mail"></ui-input>
                                    <span id="mailInvalidWarning"
                                            class="red-text"
                                            style="display: none;">
                                        {_("invalidEmail")}
                                    </span>
                                </span>
                            </div>
                            <div class="row">
                                <label class="col m5 s12 required">{_("address")}</label>
                                <span class="col m7 s12">
                                    <ui-input ref="address"
                                            size=15
                                            maxlength=100
                                            on-input={onInput}
                                            name="address"></ui-input>
                                </span>
                            </div>
                            <div class="row">
                                <label class="col m5 s12 required">{_("phone")}</label>
                                <span class="col m7 s12">
                                    <ui-input ref="phone"
                                            size=15
                                            maxlength=30
                                            on-input={onInput}
                                            name="phone"></ui-input>
                                </span>
                            </div>
                        </div>

                        <div class="center mt-6">
                            <div if={showCaptcha}
                                    ref="turnstile"
                                    class="center-align mb-6"></div>
                            <button type="button" 
                                    class="btn"
                                    onclick={onHideRegistrationClick}>
                                {_("back")}
                            </button>

                            <button type="button" 
                                    ref="btnRegister"
                                    class="btn btn-primary disabled"
                                    onclick={onRegisterClick}>
                                {_("register")}
                            </button>
                        </div>
                    </virtual>

                    <virtual if={requestSent}>
                        <h4>
                            {_("registrationSent")}
                        </h4>
                        <raw-html content={sentMessage || _("requestSent")}></raw-html>
                        <div if={showLoginAfterRegistration}
                                class="center-align mt-8">
                            <button type="button" 
                                    class="btnLogIn btn btn-primary"
                                    onclick={onLoginAfterRegistrationClick}>
                                {_("logIn")}
                            </button>
                        </div>
                    </virtual>
                </div>
            </div>
        </div>
    </div>

    <script>
        require("./page-unauthorized.scss")

        const {Connection} = require("core/Connection.js")
        const {Url} = require("core/url.js")
        const {SettingsStore} = require("core/SettingsStore.js")
        const {Localization} = require('core/Localization.js')
        const {LocalizationMeta, GetLangMeta} = require('core/Meta/Localization.meta.js')

        this.showRegistration = !!Url.getQuery().registration
        this.showLoginAfterRegistration = false
        this.language = GetLangMeta(Localization.getLocale())
        this.languageList = LocalizationMeta.langs
        this.isTurnstileInitialized = false
        this.showCaptcha = !!window.config.TURNSTILE_KEY
        this.captchaPassed = false


        onLanguageChange(evt){
            SettingsStore.changeSettings({
                language: evt.item.lang.id,
                noToast: true,
            })
        }

        onShowRegistrationClick(evt){
            evt.preventUpdate = true
            this.showRegistration = true
            this.update()
            Url.setQuery({registration: 1})
            $(".columnForm input").first().focus()
            this.startupTurnstile()
        }

        onHideRegistrationClick(){
            this.showRegistration = false
            Url.setQuery({})
        }

        onLoginClick(){
            jQuery("#htmlLoading").show()
            let query = Url.getQuery()
            if(query.next){
                window.location.href = decodeURIComponent(query.next)
            } else {
                Dispatcher.trigger("ROUTER_GO_TO", "dashboard")
            }
            window.location.reload()
        }

        onLoginAfterRegistrationClick(){
            jQuery("#htmlLoading").show()
            Dispatcher.trigger("ROUTER_GO_TO", "dashboard")
            window.location.reload()
        }

        onMailInput(value){
            this.isMailValid = isEmail(value)
            this.refreshRegisterBtnDisabled()
            $("#emailInvalidWarning", this.root).toggle(!this.isMailValid)
        }

        onPasswordInput(){
            let password = this.refs.password.getValue()
            let password2 = this.refs.password2.getValue()
            this.passwordsNotSame = password !== password2
            $("#passwordInvalidWarning", this.root).toggle(password !== "" && password2 !== "" && this.passwordsNotSame)
            this.refreshRegisterBtnDisabled()
        }

        onInput(value, name, evt, tag){
            tag.validate()
            this.refreshRegisterBtnDisabled()
        }

        onRegisterClick(){
            if(this.refs.password.getValue().indexOf('\t') != -1){
                 Dispatcher.trigger("openDialog", {
                    small: true,
                    content: _("tabInPassWarn")
                 })
            } else {
                let queryString = ["username", "fullname", "mail", "address", "phone"].map(key => {
                    return `${key}=${encodeURIComponent(this.refs[key].getValue())}`
                }).join("&")
                let url = window.config.URL_REGISTER_NEW_USER + "?" + queryString
                Connection.get({
                    url: url,
                    data: {
                        password: this.refs.password.getValue()
                    },
                    postKeys: ["password"],
                    loadingId: "user_registration",
                    done: (payload) => {
                        if(payload.error){
                            SkE.showError(payload.error)
                        } else if (payload.status == "fail"){
                            SkE.showError(payload.message)
                        } else {
                            this.showLoginAfterRegistration = payload.canLogin
                            this.requestSent = true
                            this.sentMessage = payload.message
                            this.update()
                        }
                    },
                    fail: (payload) => {
                        if(payload.error){
                            SkE.showError(payload.error)
                        } else {
                            SkE.showError(_("registrationFailed"))
                        }
                    }
                })
            }
        }

        refreshRegisterBtnDisabled(){
            let disabled = ["fullname", "username", "password" ,"password2",
                    "mail"].reduce((disabled, item) => {
                            return disabled || !this.refs[item].isValid
                        }, false)
                    || (this.showCaptcha && !this.captchaPassed)
                    || !this.isMailValid
                    || this.passwordsNotSame
            $(this.refs.btnRegister).toggleClass("disabled", disabled)
        }

        onLocaleChange(locale){
            this.language = GetLangMeta(locale)
            this.update()
        }

        startupTurnstile(){
            if(!this.isTurnstileInitialized && turnstile && this.refs.turnstile){
                turnstile.render(this.refs.turnstile, {
                    sitekey: window.config.TURNSTILE_KEY,
                    callback: function(){
                        this.captchaPassed = true
                        this.refreshRegisterBtnDisabled()
                    }.bind(this)
                })
                this.isTurnstileInitialized = true
            }
        }

        initDropdown() {
            $('#languageMenu').dropdown({constrainWidth: false})
        }

        this.on("updated", this.initDropdown)

        this.on("mount", () => {
            jQuery("#htmlLoading").fadeOut(600)
            Dispatcher.on("LOCALIZATION_CHANGE", this.onLocaleChange)
            this.initDropdown()
            if(this.showCaptcha){
                if(!document.getElementById("turnstileScript")){
                    var script = document.createElement("script")
                    script.id = "turnstileScript"
                    script.onload = this.startupTurnstile.bind(this)
                    script.src = "https://challenges.cloudflare.com/turnstile/v0/api.js?render=explicit"
                    document.body.appendChild(script)
                } else {
                    this.startupTurnstile()
                }
            }
        })

        this.on("before-unmount", () => {
            Dispatcher.off("LOCALIZATION_CHANGE", this.onLocaleChange)
        })
    </script>
</page-unauthorized>
