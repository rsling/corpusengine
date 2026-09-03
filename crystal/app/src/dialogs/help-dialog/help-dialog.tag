<help-help-tab>
    <screen-overlay is-loading={isSending}></screen-overlay>
    <br>
    <div if={!showForm} class="center-align cardBtnContainer">
        <a href={externalLink("quickStartGuide")} target="_blank" rel="noopener noreferrer">
            <div class="cardBtn card-panel">
                <i class="material-icons notranslate" aria-hidden="true">explore</i>
                <div class="title">{_("hp.startGuideTitle")}</div>
                <div class="desc">{_("hp.startGuideDesc")}</div>
            </div>
        </a>

        <a href={externalLink("userGuide")} target="_blank" rel="noopener noreferrer">
            <div class="cardBtn card-panel">
                <i class="material-icons notranslate" aria-hidden="true">help</i>
                <div class="title">{_("hp.userGuideTitle")}</div>
                <div class="desc">{_("hp.userGuideDesc")}</div>
            </div>
        </a>

        <button type="button" class="button_reset" onclick={toggleForm.bind(this, true)}>
            <div class="cardBtn card-panel">
                <i class="material-icons notranslate" aria-hidden="true">chat</i>
                <div class="title">{_("hp.supportTitle")}</div>
                <div class="desc">{_("hp.supportDesc")}</div>
            </div>
        </button>

        <button type="button" class="button_reset" onclick={onShowIntro}>
            <div class="cardBtn card-panel">
                <i class="material-icons notranslate" aria-hidden="true">featured_video</i>
                <div class="title">{_("hp.showIntro")}</div>
                <div class="desc">{_("hp.showIntroDesc")}</div>
            </div>
        </button>

        <a href="https://sketchengine.us13.list-manage.com/subscribe?u=eef7668c83c7effe98202c076&id=7a8c2ca20c" target="_blank" rel="noopener noreferrer">
            <div class="cardBtn card-panel">
                <i class="material-icons notranslate" aria-hidden="true">notifications</i>
                <div class="title">{_("hp.notificationsTitle")}</div>
                <div class="desc">{_("hp.notificationsDesc")}</div>
            </div>
        </a>

        <a href="{config.links.bibliographyOfSke}" target="_blank" rel="noopener noreferrer">
            <div class="cardBtn card-panel">
                <i class="material-icons notranslate" aria-hidden="true">library_books</i>
                <div class="title">{_("hp.bibliographyTitle")}</div>
                <div class="desc">{_("hp.bibliographyDesc")}</div>
            </div>
        </a>

        <button type="button" class="button_reset" if={news.length}
                onclick={onWhatsNewClick}>
            <div class="cardBtn card-panel">
                <i class="material-icons notranslate" aria-hidden="true">new_releases</i>
                <div class="title">{_("whatsNew")}</div>
                <div class="desc">{_("hp.whatsNewDesc")}</div>
            </div>
        </button>
    </div>

    <div if={showForm}>
        <h5>{_("hp.supportTitle")}</h5>
        <p>
            {_(isFullAccount ? "hp.supportNote" : "hp.supportNoteAnonym")}
        </p>
        <br>
        <feedback-form ref="feedback"
                on-done={onFeedbackSent}
                on-fail={onFeedbackFail}
                on-valid-change={onFeedbackValidChange}></feedback-form>

        <div class="primaryButtons">
            <button type="button" class="btn btn-flat" onclick={toggleForm.bind(this, false)}>{_("back")}</button>
            <button type="button" class="btn btn-primary disabled sendSupportMessageBtn" onclick={sendMessage}>{_("send")}</button>
        </div>
    </div>

    <script>
        const {intros} = require("common/wizards.js")
        const {Auth} = require("core/Auth.js")
        const {WhatsNew} = require("misc/whats-new/whatsnew.js")

        this.showForm = false
        this.isSending = false
        this.isFullAccount = Auth.isFullAccount()
        this.news = WhatsNew.getAllNewsList()

        toggleForm(show){
            this.showForm = show
        }

        sendMessage(){
            this.refs.feedback.send()
            this.isSending = true
            this.update()
        }

        onFeedbackSent(){
            this.isSending = false
            this.showForm = false
            this.update()
            setTimeout(() => {
                SkE.showToast(_("hp.messageSent"))
            }, 500)
        }

        onFeedbackFail(){
            this.isSending = false
            this.update()
        }

        onFeedbackValidChange(isValid){
            $(".sendSupportMessageBtn").toggleClass("disabled", !isValid)
        }

        onShowIntro(){
            this.parent.parent.modalParent.close()
            Dispatcher.trigger("ROUTER_GO_TO", "corpus", {tab: "basic"})
            setTimeout(() => {
                intros["newui"].start()
            }, 1000)
        }

        onWhatsNewClick(){
            WhatsNew.openDialog()
        }
    </script>
</help-help-tab>


<help-video-tab>
    <br>
    <div class="videoContainer">
        <div class="videoLeftCol">
            <div class="colHeader">{_("hp.videoStarting")}</div>
            <br>
            <div class="youtubeVideoContainer">
                <a if={window.config.DISABLE_EMBEDDED_YOUTUBE}
                        href={externalLink("sketchEngineIntro")}
                        target="_blank"
                        rel="noopener noreferrer"
                        class="youtubePlaceholder"
                        style="width:560px;height:315px;">
                    <img src="{window.config.CDN_URL_PREFIX}images/youtube-placeholder.jpg"
                            loading="lazy"
                            alt="Sketch Engine intro">
                </a>
                <iframe if={!window.config.DISABLE_EMBEDDED_YOUTUBE}
                        width="560"
                        height="315"
                        src={externalLink("sketchEngineIntro")}
                        frameborder="0"
                        allow="autoplay; encrypted-media"
                        allowfullscreen
                        loading="lazy"
                        title={_("clickToOpenVideo")}></iframe>
            </div>
        </div>
        <div class="videoRightCol">
            <div class="colHeader">{_("videoLessons")}</div>
            <br>
            {_("hp.youtube1")}<a href={externalLink("youtubeChannel")} target="_blank" rel="noopener noreferrer">{_("hp.youtube2")}</a>
            <br><br>
            <div>
                <a href={externalLink("youtubeChannel")} target="_blank" rel="noopener noreferrer">
                    <svg version="1.1" id="Layer_1" xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" x="0px" y="0px"
                         viewBox="0 0 380.9 85" xml:space="preserve" style="width: 140px;">
                        <g>
                            <path class="help-youtube-st0" d="M118.9,13.3c-1.4-5.2-5.5-9.3-10.7-10.7C98.7,0,60.7,0,60.7,0s-38,0-47.5,2.5C8.1,3.9,3.9,8.1,2.5,13.3
                                C0,22.8,0,42.5,0,42.5s0,19.8,2.5,29.2c1.4,5.2,5.5,9.3,10.7,10.7C22.8,85,60.7,85,60.7,85s38,0,47.5-2.5
                                c5.2-1.4,9.3-5.5,10.7-10.7c2.5-9.5,2.5-29.2,2.5-29.2S121.5,22.8,118.9,13.3z"/>
                            <polygon class="help-youtube-st1" points="48.6,60.7 80.2,42.5 48.6,24.3  "/>
                        </g>
                        <g>
                            <g>
                                <path class="help-youtube-st2" d="M176.3,77.4c-2.4-1.6-4.1-4.1-5.1-7.6c-1-3.4-1.5-8-1.5-13.6v-7.7c0-5.7,0.6-10.3,1.7-13.8
                                    c1.2-3.5,3-6,5.4-7.6c2.5-1.6,5.7-2.4,9.7-2.4c3.9,0,7.1,0.8,9.5,2.4c2.4,1.6,4.1,4.2,5.2,7.6c1.1,3.4,1.7,8,1.7,13.8v7.7
                                    c0,5.7-0.5,10.2-1.6,13.7c-1.1,3.4-2.8,6-5.2,7.6c-2.4,1.6-5.7,2.4-9.8,2.4C182.1,79.8,178.7,79,176.3,77.4z M189.8,69
                                    c0.7-1.7,1-4.6,1-8.5V43.9c0-3.8-0.3-6.6-1-8.4c-0.7-1.8-1.8-2.6-3.5-2.6c-1.6,0-2.8,0.9-3.4,2.6c-0.7,1.8-1,4.6-1,8.4v16.6
                                    c0,3.9,0.3,6.8,1,8.5c0.6,1.7,1.8,2.6,3.5,2.6C188,71.6,189.1,70.8,189.8,69z"/>
                                <path class="help-youtube-st2" d="M360.9,56.3V59c0,3.4,0.1,6,0.3,7.7c0.2,1.7,0.6,3,1.3,3.7c0.6,0.8,1.6,1.2,3,1.2c1.8,0,3-0.7,3.7-2.1
                                    c0.7-1.4,1-3.7,1.1-7l10.3,0.6c0.1,0.5,0.1,1.1,0.1,1.9c0,4.9-1.3,8.6-4,11s-6.5,3.6-11.4,3.6c-5.9,0-10-1.9-12.4-5.6
                                    c-2.4-3.7-3.6-9.4-3.6-17.2v-9.3c0-8,1.2-13.8,3.7-17.5c2.5-3.7,6.7-5.5,12.6-5.5c4.1,0,7.3,0.8,9.5,2.3c2.2,1.5,3.7,3.9,4.6,7
                                    c0.9,3.2,1.3,7.6,1.3,13.2v9.1H360.9z M362.4,33.9c-0.6,0.8-1,2-1.2,3.7c-0.2,1.7-0.3,4.3-0.3,7.8v3.8h8.8v-3.8
                                    c0-3.4-0.1-6-0.3-7.8c-0.2-1.8-0.7-3-1.3-3.7c-0.6-0.7-1.6-1.1-2.8-1.1C363.9,32.7,363,33.1,362.4,33.9z"/>
                                <path class="help-youtube-st2" d="M147.1,55.3L133.5,6h11.9l4.8,22.3c1.2,5.5,2.1,10.2,2.7,14.1h0.3c0.4-2.8,1.3-7.4,2.7-14l5-22.4h11.9
                                    L159,55.3v23.6h-11.8V55.3z"/>
                                <path class="help-youtube-st2" d="M241.6,25.7v53.3h-9.4l-1-6.5h-0.3c-2.5,4.9-6.4,7.4-11.5,7.4c-3.5,0-6.1-1.2-7.8-3.5
                                    c-1.7-2.3-2.5-5.9-2.5-10.9V25.7h12v39.1c0,2.4,0.3,4.1,0.8,5.1c0.5,1,1.4,1.5,2.6,1.5c1,0,2-0.3,3-1c1-0.6,1.7-1.4,2.1-2.4V25.7
                                    H241.6z"/>
                                <path class="help-youtube-st2" d="M303.1,25.7v53.3h-9.4l-1-6.5h-0.3c-2.5,4.9-6.4,7.4-11.5,7.4c-3.5,0-6.1-1.2-7.8-3.5
                                    c-1.7-2.3-2.5-5.9-2.5-10.9V25.7h12v39.1c0,2.4,0.3,4.1,0.8,5.1c0.5,1,1.4,1.5,2.6,1.5c1,0,2-0.3,3-1c1-0.6,1.7-1.4,2.1-2.4V25.7
                                    H303.1z"/>
                                <path class="help-youtube-st2" d="M274.2,15.7h-11.9v63.2h-11.7V15.7h-11.9V6h35.5V15.7z"/>
                                <path class="help-youtube-st2" d="M342.8,34.2c-0.7-3.4-1.9-5.8-3.5-7.3c-1.6-1.5-3.9-2.3-6.7-2.3c-2.2,0-4.3,0.6-6.2,1.9
                                    c-1.9,1.2-3.4,2.9-4.4,4.9h-0.1l0-28.1h-11.6v75.6h9.9l1.2-5h0.3c0.9,1.8,2.3,3.2,4.2,4.3c1.9,1,3.9,1.6,6.2,1.6
                                    c4.1,0,7-1.9,8.9-5.6c1.9-3.7,2.9-9.6,2.9-17.5v-8.4C343.8,42.2,343.5,37.5,342.8,34.2z M331.8,55.9c0,3.9-0.2,6.9-0.5,9.1
                                    c-0.3,2.2-0.9,3.8-1.6,4.7c-0.8,0.9-1.8,1.4-3,1.4c-1,0-1.9-0.2-2.7-0.7c-0.8-0.5-1.5-1.2-2-2.1V38.1c0.4-1.4,1.1-2.6,2.1-3.6
                                    c1-0.9,2.1-1.4,3.2-1.4c1.2,0,2.2,0.5,2.8,1.4c0.7,1,1.1,2.6,1.4,4.8c0.3,2.3,0.4,5.5,0.4,9.6V55.9z"/>
                            </g>
                        </g>
                    </svg>
                    <span class="visually-hidden">{_("youtubeChannel")}</span>
                </a>
            </div>
        </div>
    </div>
</help-video-tab>


<help-keyboard-tab>
    <br>
    <div class="noteBar background-color-blue-100">
        {_("hp.hotkeysDesc")}
    </div>
    <img src="{window.config.CDN_URL_PREFIX}images/hotkeys.gif" alt="" loading="lazy">
    <div each={feature, featureId in hotkeys} class="hotkeyFeature">
        <div class="h4-styles">{feature.label}</div>
        <div class="hotkeys-switch-row">
            <span class="hotkeys-off">{_("turnOff")}</span>

            <ui-switch
                name="hotkeys_switch"
                aria-label={feature.label}
                riot-value={hotkeysEnabled}
                on-change={toggleHotkeys}>
            </ui-switch>

            <span class="hotkeys-on">{_("turnOn")}</span>
        </div>
        <div each={hotkey in feature.bindings} if={!hotkey.hidden}>
            <span class="key">
                <raw-html content={this.parent.parent.getHotkeyShortcut(hotkey)}></raw-html>
            </span>
            <span class="action">
                <raw-html content={addFormatting(_(hotkey.help))}></raw-html>
            </span>
        </div>
    </div>

    <script>
        const {HotkeysMeta} = require("core/Meta/Hotkeys.meta.js")
        const {SettingsStore} = require("core/SettingsStore.js")

        this.hotkeys = HotkeysMeta

        getHotkeyShortcut(hotkey){
            return hotkey.key.split(" ").map((key) => {
                return "<b>" + key + "</b>";
            }).join(" <small> " + _("hp.then") + " </small> ")
        }

        addFormatting(text){
            let open = false
            while(text.indexOf("**") != -1){
                text = text.replace("**", open ? "</b>" : "<b>")
                open = !open
            }
            if (open){
                text += "<b>"
            }
            return text
        }

        this.on("before-mount", () => {
            this.hotkeysEnabled = (SettingsStore.get("hotkeysEnabled") !== false)

            this._settingsHandler = () => {
                this.hotkeysEnabled = (SettingsStore.get("hotkeysEnabled") !== false)
                this.update()
            }

            SettingsStore.on("change", this._settingsHandler)
        })

        this.on("unmount", () => {
            SettingsStore.off("change", this._settingsHandler)
        })

        toggleHotkeys(value) {
            SettingsStore.changeSettings({
                hotkeysEnabled: value
            })
        }

    </script>
</help-keyboard-tab>



<help-dialog class="help-dialog">
    <ui-tabs active={opts.tab || "help"} tabs={tabs}></ui-tabs>

    <div class="socials">
        <span>{_("hp.stayConnected")}</span>
        <a href="https://www.facebook.com/SketchEngine/" target="_blank" rel="noopener noreferrer" aria-label={_("facebookPage")}>
            <svg role="img" fill="#3b5998" viewBox="0 0 24 24" xmlns="http://www.w3.org/2000/svg">
                <path d="M22.676 0H1.324C.593 0 0 .593 0 1.324v21.352C0 23.408.593 24 1.324 24h11.494v-9.294H9.689v-3.621h3.129V8.41c0-3.099 1.894-4.785 4.659-4.785 1.325 0 2.464.097 2.796.141v3.24h-1.921c-1.5 0-1.792.721-1.792 1.771v2.311h3.584l-.465 3.63H16.56V24h6.115c.733 0 1.325-.592 1.325-1.324V1.324C24 .593 23.408 0 22.676 0"/>
            </svg>
        </a>
        <a href="https://twitter.com/SketchEngine" target="_blank" rel="noopener noreferrer" aria-label={_("twitterPage")}>
            <svg role="img" viewBox="0 0 1200 1227" xmlns="http://www.w3.org/2000/svg">
                <path d="M714.163 519.284L1160.89 0H1055.03L667.137 450.887L357.328 0H0L468.492 681.821L0 1226.37H105.866L515.491 750.218L842.672 1226.37H1200L714.137 519.284H714.163ZM569.165 687.828L521.697 619.934L144.011 79.6944H306.615L611.412 515.685L658.88 583.579L1055.08 1150.3H892.476L569.165 687.854V687.828Z"/>
            </svg>
        </a>
        <a href="https://www.youtube.com/channel/UCo2fn2_SNxCikCSAFCBcWBw" target="_blank" rel="noopener noreferrer" aria-label={_("youtubeChannel")}>
            <svg role="img" fill="#FF0000" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24">
                <path class="a" d="M23.495 6.205a3.007 3.007 0 0 0-2.088-2.088c-1.87-.501-9.396-.501-9.396-.501s-7.507-.01-9.396.501A3.007 3.007 0 0 0 .527 6.205a31.247 31.247 0 0 0-.522 5.805 31.247 31.247 0 0 0 .522 5.783 3.007 3.007 0 0 0 2.088 2.088c1.868.502 9.396.502 9.396.502s7.506 0 9.396-.502a3.007 3.007 0 0 0 2.088-2.088 31.247 31.247 0 0 0 .5-5.783 31.247 31.247 0 0 0-.5-5.805zM9.609 15.601V8.408l6.264 3.602z"/>
            </svg>
        </a>
        <a href="https://www.linkedin.com/groups/4293299/" target="_blank" rel="noopener noreferrer" aria-label={_("linkedinPage")}>
            <svg role="img" fill="#0077B5" viewBox="0 0 24 24" xmlns="http://www.w3.org/2000/svg">
                <path d="M20.447 20.452h-3.554v-5.569c0-1.328-.027-3.037-1.852-3.037-1.853 0-2.136 1.445-2.136 2.939v5.667H9.351V9h3.414v1.561h.046c.477-.9 1.637-1.85 3.37-1.85 3.601 0 4.267 2.37 4.267 5.455v6.286zM5.337 7.433c-1.144 0-2.063-.926-2.063-2.065 0-1.138.92-2.063 2.063-2.063 1.14 0 2.064.925 2.064 2.063 0 1.139-.925 2.065-2.064 2.065zm1.782 13.019H3.555V9h3.564v11.452zM22.225 0H1.771C.792 0 0 .774 0 1.729v20.542C0 23.227.792 24 1.771 24h20.451C23.2 24 24 23.227 24 22.271V1.729C24 .774 23.2 0 22.222 0h.003z"/>
            </svg>
        </a>
        <a href="https://bsky.app/profile/sketchengine.eu" target="_blank" rel="noopener noreferrer" aria-label={_("blueSkyPage")}>
            <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 600 530" version="1.1">
                <path d="m135.72 44.03c66.496 49.921 138.02 151.14 164.28 205.46 26.262-54.316 97.782-155.54 164.28-205.46 47.98-36.021 125.72-63.892 125.72 24.795 0 17.712-10.155 148.79-16.111 170.07-20.703 73.984-96.144 92.854-163.25 81.433 117.3 19.964 147.14 86.092 82.697 152.22-122.39 125.59-175.91-31.511-189.63-71.766-2.514-7.3797-3.6904-10.832-3.7077-7.8964-0.0174-2.9357-1.1937 0.51669-3.7077 7.8964-13.714 40.255-67.233 197.36-189.63 71.766-64.444-66.128-34.605-132.26 82.697-152.22-67.108 11.421-142.55-7.4491-163.25-81.433-5.9562-21.282-16.111-152.36-16.111-170.07 0-88.687 77.742-60.816 125.72-24.795z" fill="#1185fe"/>
            </svg>
        </a>
        <a href="https://www.instagram.com/sketch_engine/" target="_blank" rel="noopener noreferrer" aria-label={_("instagramPage")}>
            <svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" xmlns:sodipodi="http://sodipodi.sourceforge.net/DTD/sodipodi-0.dtd" xmlns:inkscape="http://www.inkscape.org/namespaces/inkscape" viewBox="0 0 264 264" inkscape:version="1.0.1 (3bc2e813f5, 2020-09-07)" sodipodi:docname="Instagram_(2022).svg"><defs><radialGradient id="f" cx="158.429" cy="578.088" r="52.3515" xlink:href="#a" gradientUnits="userSpaceOnUse" gradientTransform="matrix(0 -4.03418 4.28018 0 -2332.2273 942.2356)" fx="158.429" fy="578.088"/><radialGradient inkscape:collect="always" xlink:href="#b" id="g" gradientUnits="userSpaceOnUse" gradientTransform="matrix(.67441 -1.16203 1.51283 .87801 -814.3657 -47.8354)" cx="172.6149" cy="600.6924" fx="172.6149" fy="600.6924" r="65"/><radialGradient inkscape:collect="always" xlink:href="#c" id="h" cx="144.012" cy="51.3367" fx="144.012" fy="51.3367" r="67.081" gradientTransform="matrix(-2.3989 .67549 -.23008 -.81732 464.9957 -26.4035)" gradientUnits="userSpaceOnUse"/><radialGradient inkscape:collect="always" xlink:href="#d" id="e" gradientUnits="userSpaceOnUse" gradientTransform="matrix(-3.10797 .87652 -.6315 -2.23914 1345.6503 1374.1983)" cx="199.7884" cy="628.4379" fx="199.7884" fy="628.4379" r="52.3515"/><linearGradient inkscape:collect="always" id="d"><stop offset="0" stop-color="#ff005f"/><stop offset="1" stop-color="#fc01d8"/></linearGradient><linearGradient id="c"><stop offset="0" stop-color="#780cff"/><stop stop-color="#820bff" offset="1" stop-opacity="0"/></linearGradient><linearGradient inkscape:collect="always" id="b"><stop offset="0" stop-color="#fc0"/><stop offset="1" stop-color="#fc0" stop-opacity="0"/></linearGradient><linearGradient id="a"><stop offset="0" stop-color="#fc0"/><stop offset=".1242" stop-color="#fc0"/><stop offset=".5672" stop-color="#fe4a05"/><stop offset=".6942" stop-color="#ff0f3f"/><stop offset="1" stop-color="#fe0657" stop-opacity="0"/></linearGradient></defs><sodipodi:namedview pagecolor="#ffffff" bordercolor="#666666" borderopacity="1" inkscape:pageopacity="0" inkscape:pageshadow="2" inkscape:zoom=".515" inkscape:cx="500" inkscape:cy="500" inkscape:document-units="mm" inkscape:current-layer="layer1" inkscape:document-rotation="0" showgrid="false" inkscape:window-width="1366" inkscape:window-height="705" inkscape:window-x="-8" inkscape:window-y="-8" inkscape:window-maximized="1"/><g inkscape:label="Layer 1" inkscape:groupmode="layer"><path d="M204.1503 18.1429c-55.2305 0-71.3834.057-74.5232.3175-11.3342.9424-18.387 2.7275-26.0708 6.554-5.9214 2.9413-10.5915 6.3506-15.2005 11.1298-8.3938 8.7157-13.481 19.4383-15.3226 32.1842-.8953 6.1877-1.1558 7.4496-1.2087 39.0558-.0203 10.5354 0 24.4007 0 42.9984 0 55.2008.061 71.3418.3256 74.4764.9157 11.032 2.6453 17.9728 6.3081 25.565 7 14.5329 20.369 25.4428 36.119 29.5137 5.4535 1.4044 11.4767 2.1779 19.2092 2.5442 3.2762.1425 36.6684.2443 70.081.2443 33.4127 0 66.8253-.0407 70.02-.2035 8.9535-.4214 14.1526-1.1195 19.9011-2.6054 15.8517-4.0912 28.9767-14.8383 36.119-29.5748 3.5916-7.409 5.4128-14.6144 6.237-25.0704.179-2.2796.2543-38.6263.2543-74.924 0-36.304-.0814-72.5835-.2605-74.8632-.8343-10.6249-2.6555-17.7692-6.363-25.3207-3.0421-6.1816-6.42-10.798-11.324-15.518-8.752-8.3616-19.4555-13.4502-32.2101-15.2902-6.18-.8936-7.411-1.1582-39.033-1.2131z" inkscape:connector-curvature="0" fill="url(#e)" transform="translate(-71.8155 -18.1429)"/><path d="M204.1503 18.1429c-55.2305 0-71.3834.057-74.5232.3175-11.3342.9424-18.387 2.7275-26.0708 6.554-5.9214 2.9413-10.5915 6.3506-15.2005 11.1298-8.3938 8.7157-13.481 19.4383-15.3226 32.1842-.8953 6.1877-1.1558 7.4496-1.2087 39.0558-.0203 10.5354 0 24.4007 0 42.9984 0 55.2008.061 71.3418.3256 74.4764.9157 11.032 2.6453 17.9728 6.3081 25.565 7 14.5329 20.369 25.4428 36.119 29.5137 5.4535 1.4044 11.4767 2.1779 19.2092 2.5442 3.2762.1425 36.6684.2443 70.081.2443 33.4127 0 66.8253-.0407 70.02-.2035 8.9535-.4214 14.1526-1.1195 19.9011-2.6054 15.8517-4.0912 28.9767-14.8383 36.119-29.5748 3.5916-7.409 5.4128-14.6144 6.237-25.0704.179-2.2796.2543-38.6263.2543-74.924 0-36.304-.0814-72.5835-.2605-74.8632-.8343-10.6249-2.6555-17.7692-6.363-25.3207-3.0421-6.1816-6.42-10.798-11.324-15.518-8.752-8.3616-19.4555-13.4502-32.2101-15.2902-6.18-.8936-7.411-1.1582-39.033-1.2131z" inkscape:connector-curvature="0" fill="url(#f)" transform="translate(-71.8155 -18.1429)"/><path d="M204.1503 18.1429c-55.2305 0-71.3834.057-74.5232.3175-11.3342.9424-18.387 2.7275-26.0708 6.554-5.9214 2.9413-10.5915 6.3506-15.2005 11.1298-8.3938 8.7157-13.481 19.4383-15.3226 32.1842-.8953 6.1877-1.1558 7.4496-1.2087 39.0558-.0203 10.5354 0 24.4007 0 42.9984 0 55.2008.061 71.3418.3256 74.4764.9157 11.032 2.6453 17.9728 6.3081 25.565 7 14.5329 20.369 25.4428 36.119 29.5137 5.4535 1.4044 11.4767 2.1779 19.2092 2.5442 3.2762.1425 36.6684.2443 70.081.2443 33.4127 0 66.8253-.0407 70.02-.2035 8.9535-.4214 14.1526-1.1195 19.9011-2.6054 15.8517-4.0912 28.9767-14.8383 36.119-29.5748 3.5916-7.409 5.4128-14.6144 6.237-25.0704.179-2.2796.2543-38.6263.2543-74.924 0-36.304-.0814-72.5835-.2605-74.8632-.8343-10.6249-2.6555-17.7692-6.363-25.3207-3.0421-6.1816-6.42-10.798-11.324-15.518-8.752-8.3616-19.4555-13.4502-32.2101-15.2902-6.18-.8936-7.411-1.1582-39.033-1.2131z" inkscape:connector-curvature="0" fill="url(#g)" transform="translate(-71.8155 -18.1429)"/><path d="M204.1503 18.1429c-55.2305 0-71.3834.057-74.5232.3175-11.3342.9424-18.387 2.7275-26.0708 6.554-5.9214 2.9413-10.5915 6.3506-15.2005 11.1298-8.3938 8.7157-13.481 19.4383-15.3226 32.1842-.8953 6.1877-1.1558 7.4496-1.2087 39.0558-.0203 10.5354 0 24.4007 0 42.9984 0 55.2008.061 71.3418.3256 74.4764.9157 11.032 2.6453 17.9728 6.3081 25.565 7 14.5329 20.369 25.4428 36.119 29.5137 5.4535 1.4044 11.4767 2.1779 19.2092 2.5442 3.2762.1425 36.6684.2443 70.081.2443 33.4127 0 66.8253-.0407 70.02-.2035 8.9535-.4214 14.1526-1.1195 19.9011-2.6054 15.8517-4.0912 28.9767-14.8383 36.119-29.5748 3.5916-7.409 5.4128-14.6144 6.237-25.0704.179-2.2796.2543-38.6263.2543-74.924 0-36.304-.0814-72.5835-.2605-74.8632-.8343-10.6249-2.6555-17.7692-6.363-25.3207-3.0421-6.1816-6.42-10.798-11.324-15.518-8.752-8.3616-19.4555-13.4502-32.2101-15.2902-6.18-.8936-7.411-1.1582-39.033-1.2131z" inkscape:connector-curvature="0" fill="url(#h)" transform="translate(-71.8155 -18.1429)"/><path d="M132.3452 33.973c-26.7167 0-30.0696.1167-40.5629.5939-10.4727.4792-17.6212 2.136-23.8762 4.567-6.4701 2.5107-11.9586 5.8693-17.4265 11.3352-5.472 5.464-8.8332 10.9483-11.354 17.4116-2.4389 6.2524-4.099 13.3976-4.5703 23.8585-.4693 10.4854-.5923 13.8379-.5923 40.5348 0 26.697.1189 30.0371.5943 40.5225.4817 10.465 2.1397 17.6082 4.5703 23.8585 2.5147 6.4654 5.8758 11.9497 11.3458 17.4136 5.466 5.468 10.9544 8.8349 17.4204 11.3456 6.259 2.4309 13.4097 4.0877 23.8803 4.567 10.4933.477 13.8441.5938 40.5588.5938 26.7188 0 30.0615-.1167 40.5547-.5939 10.4728-.4792 17.6295-2.136 23.8885-4.567 6.4681-2.5106 11.9484-5.8775 17.4143-11.3455 5.472-5.4639 8.8332-10.9482 11.354-17.4115 2.4183-6.2524 4.0784-13.3976 4.5703-23.8585.4713-10.4854.5943-13.8277.5943-40.5246 0-26.697-.123-30.0473-.5943-40.5328-.4919-10.465-2.152-17.6081-4.5703-23.8584-2.5208-6.4654-5.882-11.9498-11.354-17.4137-5.4721-5.468-10.9442-8.8266-17.4204-11.3353-6.2714-2.4309-13.424-4.0877-23.8967-4.5669-10.4933-.4772-13.8339-.5939-40.5588-.5939zm-8.825 17.7147c2.6193-.0041 5.5418 0 8.825 0 26.2659 0 29.379.0942 39.7513.5652 9.5915.4383 14.7971 2.0397 18.2648 3.3852 4.5908 1.7817 7.8638 3.9116 11.3048 7.3521 3.4431 3.4406 5.5745 6.7173 7.3617 11.3046 1.3465 3.461 2.9512 8.6628 3.3877 18.2472.4714 10.3625.5739 13.4754.5739 39.7095 0 26.234-.1025 29.347-.5739 39.7095-.4386 9.5843-2.0412 14.7861-3.3877 18.2471-1.783 4.5874-3.9186 7.8539-7.3617 11.2923-3.443 3.4406-6.712 5.5704-11.3048 7.3521-3.4636 1.3517-8.6733 2.949-18.2648 3.3873-10.3702.471-13.4854.5734-39.7513.5734-26.2679 0-29.381-.1024-39.7513-.5734-9.5914-.4423-14.797-2.0438-18.2668-3.3893-4.5908-1.7817-7.87-3.9116-11.313-7.3521-3.4431-3.4405-5.5745-6.709-7.3617-11.2985-1.3465-3.461-2.9512-8.6628-3.3877-18.2471-.4714-10.3626-.5657-13.4754-.5657-39.7259 0-26.2504.0943-29.347.5657-39.7095.4386-9.5844 2.0412-14.7861 3.3877-18.2512 1.783-4.5874 3.9186-7.8641 7.3617-11.3046 3.443-3.4406 6.7222-5.5704 11.313-7.3562 3.4677-1.3517 8.6754-2.949 18.2668-3.3894 9.075-.4096 12.5919-.5324 30.9264-.553zm61.3363 16.322c-6.5173 0-11.805 5.2776-11.805 11.792 0 6.5125 5.2877 11.7962 11.805 11.7962 6.5172 0 11.8049-5.2837 11.8049-11.7962 0-6.5124-5.2877-11.796-11.805-11.796zm-52.5113 13.7826c-27.8993 0-50.5191 22.6031-50.5191 50.4817 0 27.8786 22.6198 50.4714 50.5191 50.4714s50.511-22.5928 50.511-50.4714c0-27.8786-22.6137-50.4817-50.513-50.4817zm0 17.7147c18.109 0 32.7914 14.6694 32.7914 32.767 0 18.0956-14.6824 32.767-32.7914 32.767-18.111 0-32.7913-14.6714-32.7913-32.767 0-18.0976 14.6803-32.767 32.7913-32.767z" inkscape:connector-curvature="0" fill="#fff"/></g></svg>
        </a>
    </div>

    <script>
        require("./help-dialog.scss")

        this.tabs = [{
            tabId: "help",
            labelId: "hp.helpAndSupport",
            tag: "help-help-tab"
        }, {
            tabId: "video",
            labelId: "videoLessons",
            tag: "help-video-tab"
        }, {
            tabId: "keyboard",
            labelId: "hp.keyboardShortcuts",
            tag: "help-keyboard-tab"
        }]
    </script>
</help-dialog>
