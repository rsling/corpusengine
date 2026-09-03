<profile-dialog class="profile-dialog {isAcademic: isAcademic}">
    <div if={isAcademic}
            class="academicWarning">
        <button type="button" onclick={openAcademicSubscription}
                class="inlineBlock button_reset"
                aria-label={_("openInNewTab")}>
            {_("academicUseOnly")}
            <i class="material-icons notranslate material-clickable" aria-hidden="true">open_in_new</i>
        </button>
    </div>
    <br>
    <div class="h4-styles">{user.full_name} <span class="headerId"style="">(ID: {user.id})</span></div>
    <button type="button" onclick={goTo.bind(this, window.config.URL_RASPI + "#account/overview")} class="btn t_btn_subscripion">{_("subscriptionInvoicing")}</button>
    <button type="button" class="btn t_btn_password" onclick={onChangePasswordClick}>{_("changePassword")}</button>
    <br><br>

    <div class="row">
        <div class="col m5 s12">{_("username")}</div>
        <div class="col m7 s12">{user.username}</div>
    </div>
    <div class="row">
        <div class="col m5 s12">{_("email")}</div>
        <div class="col m7 s12">{user.email}</div>
    </div>
    <div class="row">
        <div class="col m5 s12">{_("licenceType")}</div>
        <div class="col m7 s12">{_(user.licence_type)}</div>
    </div>
    <div class="row" if={isSiteLicence && session.site_licence.end_date}>
        <div class="col m5 s12">{_("licenceEndDate")}</div>
        <div class="col m7 s12">{window.Formatter.date(new Date(session.site_licence.end_date), {year: "numeric", month: "long", day: "numeric"})}</div>
    </div>
    <div class="row">
        <div class="col m5 s12">{_("spaceUsage")}</div>
        <div class="col m7 s12">
            {space.used_str} <virtual if={space.total}>{_("of")} {space.total_str} ({space.percent}%)
            <button type="button" 
                    if={isSiteLicence}
                    class="btn btn-small btn-floating requestMoreSpaceBtn"
                    onclick={onRequestMoreSpaceClick}>
                <i class="material-icons notranslate" aria-hidden="true">add</i>
                <span class="visually-hidden">{_("requestMoreSpace")}</span>
            </button></virtual>
        </div>
    </div>
    <div class="row" if={(space.upload_limit.end_date !== space.upload_limit.start_date)}>
        <div class="col m5 s12">{_("uploadLimitLabel")}</div>
        <div class="col m7 s12">
            {space.upload_limit.used} {_("of")} {space.upload_limit.limit} ({space.upload_limit.percent}%)
        </div>
    </div>
    <div class="row" if={user.academic}>
        <div class="col m5 s12">{_("academicUser")}</div>
        <div class="col m7 s12">{_("yes")}</div>
    </div>
    <div class="row">
        <div class="col m5 s12">{_("skeApiKey")}</div>
        <div class="col m7 s12">
            <div>
                <span class="monospace t_key">{user.api_key}</span><button 
                        type="button"
                        class="iconButton btn-flat btn-floating btn-small tooltipped ml-1"
                        data-tooltip="{_("copyAPI")}"
                        onclick={onCopyAPIClick}>
                    <i class="material-icons notranslate">content_copy</i>
                </button>
            </div>
            <button type="button"
                    onclick={onGenNewApiKey}
                    class="button_reset generateNewApiKeyBtn">{_("genNewSkEApiKey")}</button>
        </div>
    </div>
    <div class="row">
        <div class="col offset-m5 offset-s12 m7 s12">

        </div>
    </div>
    <div class="row">
        <div class="col m5 s12">{_("skeApiUrl")}</div>
        <div class="col m7 s12"> {config.URL_API || config.URL_BONITO}</div>
    </div>
    <div class="row">
        <div class="col m5 s12">{_("skeApiDoc")}</div>
        <div class="col m7 s12">
            <a href="{config.links.skeApiDoc}"
                    target="_blank"
                    class="apiDocLink">
                {_("open")}
                <i class="material-icons tiny">open_in_new</i>
            </a>
        </div>
    </div>
    <div if={isSiteLicence}
            class="row">
        <div class="col m5 s12">
            Account admins
            <small class="adminsNote block grey-text">
                Admins can add or pause users and change their storage space.
            </small>
        </div>
        <div class="col m7 s12 groupAccountAdmins">

            <div if={isGroupAccountAdminsLoading}
                    class="grey-text">
                {_("loading")}
            </div>
            <div if={!isGroupAccountAdminsLoading && !groupAccountAdmins.length}
                    class="grey-text">
                {_("noGroupAdminsFound")}
            </div>
            <div each={admin in groupAccountAdmins}>
                {admin}
            </div>
        </div>
    </div>

    <script>
        require("./profile-dialog.scss")
        const {Connection} = require("core/Connection.js")
        const {Auth} = require("core/Auth.js")
        const Dialogs = require("dialogs/dialogs.js")
        this.mixin("tooltip-mixin")

        this.user = Auth.getUser()
        this.space = Auth.getSpace()
        this.isSiteLicence = Auth.isSiteLicence()
        this.isAcademic = Auth.isAcademic()
        this.session = Auth.getSession()
        this.groupAccountAdmins = []

        this.on("before-mount", () => {
            if(this.isSiteLicence){
                this.isGroupAccountAdminsLoading = true
                Connection.get({
                    url: `${window.config.URL_CA}site_licences/${Auth.getSiteLicence().id}/admins`,
                    done: function(payload){
                        this.groupAccountAdmins = Object.values(payload.data).map(admin => admin.full_name).sort()
                    }.bind(this),
                    fail: (payload) => {
                        SkE.showError("Could not group account admins.", getPayloadError(payload))
                    },
                    always: () => {
                        this.isGroupAccountAdminsLoading = false
                        this.update()
                    }

                })
            }
        })

        onChangePasswordClick(){
            Dialogs.showChangePasswordDialog()
        }

        goTo(url){
            window.location.href = url
        }

        openAcademicSubscription(){
            window.open(externalLink("academicSubscription"), "_blank")
        }

        onGenNewApiKey(){
            Connection.get({
                query: "",
                loadingId: "generateNewApiKey",
                url: window.config.URL_CA + "users/me/generate_api_key",
                xhrParams: {
                    method: "post",
                    data: JSON.stringify({}),
                    contentType: "application/json"
                },
                done: (payload) => {
                    this.user.api_key = payload.result
                    this.update()
                },
                fail: payload => {
                    SkE.showError("Could not generate new API key.", getPayloadError(payload))
                }
            })
        }

        onRequestMoreSpaceClick(evt){
            Dialogs.showRequestMoreSpaceDialog()
        }

        onCopyAPIClick(){
            window.copyToClipboard(this.user.api_key, SkE.showToast.bind(null, _("copied")))
        }

        Dispatcher.trigger("RELOAD_USER_SPACE")
        Dispatcher.one("USER_SPACE_RELOADED", (space) => {
            this.space = space
            this.update()
        })
    </script>
</profile-dialog>
