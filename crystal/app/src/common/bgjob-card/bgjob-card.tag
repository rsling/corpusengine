<bgjob-card>
    <div class="card-panel greyCard" style="max-width: 700px;">
        <span class="right">
            <preloader-spinner if={opts.isLoading} small=1></preloader-spinner>
        </span>
        <div class="h5-styles card-title">{_("bj.bgJob")}</div>
        <p>{_(window.permissions.bgjobs ? "bj.bgJobStarted" : "bj.bgJobStartedOpen")}
            <i style="vertical-align: bottom;"
                class="material-icons color-blue-600">timelapse</i>
        </p>
        <ui-switch if={isFullAaccount}
                label-id="getNotification"
                name="notify"
                class="notification tooltipped"
                checked={notify}
                on-change={onNotificationClick}
                data-tooltip={notify ? _("stopNotification") : _("getNotification")}>
        </ui-switch>
        <div class="progress" style="opacity: 0.7; margin-bottom: 0; margin-top: 1em;">
            <div class={window.permissions.bgjobs ? "determinate" : "indeterminate"}
                    style="width: {Math.max(parseInt(opts.progress), 1)}%"></div>
        </div>
        <div if={opts.desc}
                class="center grey-text"
                style="font-size: 14px;">
            {opts.desc}
        </div>
    </div>
    <div class="card-action mb-5" if={window.permissions.bgjobs}>
        <a href="#bgjobs" class="btn btn-flat grey lighten-3">
            {_("bj.manage")}
        </a>
    </div>

    <script>
        require("./bgjob-card.scss")
        const {Connection} = require("core/Connection.js")
        const {Auth} = require("core/Auth.js")
        this.mixin("tooltip-mixin")

        this.notify = this.opts.notify || false
        this.isFullAccount = Auth.isFullAccount()

        onNotificationClick(){
            Connection.get({
                url: window.config.URL_BONITO + "jobproxy",
                data: {task: "job_change", jobid: opts.jobid, key: this.notify ? "notifyrm" : "notify"},
                done: (payload) => {
                    SkE.showToast(_(this.notify ? "isNotNotified" : "isNotified"))
                    this.notify = !this.notify
                    this.update()
                },
                fail: this.onFail.bind(this, _("mailToggleFail"))
            })
        }

        onFail(defaultError, payload){
            SkE.showError(payload.error ? payload.error : defaultError)
        }
    </script>
</bgjob-card>
