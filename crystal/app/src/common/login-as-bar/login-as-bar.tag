<login-as-bar class="login-as-bar">
    <div ref="container" class="la-container center-align z-depth-1">
        <div class="la-content">
            <i class="la-icon material-icons" aria-hidden="true">supervisor_account</i>
            <span class="la-message" ref="content">
                Logged-in as: <b>{loginAsUser}</b>
            </span>
            <button type="button" class="btn btn-secondary" onclick={onLogoutAs}>
                {_("logoutAs")}
            </button>
        </div>
    </div>
    <script>
        require("./login-as-bar.scss")
        const {Auth} = require('core/Auth.js')

        updateAttributes(){
            let user = Auth.getUser()
            this.loginAsUser = (user && user.username) || Auth.getSession().emulated_user || ""
        }
        this.updateAttributes()

        onLogoutAs(){
            Auth.logoutAs()
        }

        this.on("update", this.updateAttributes)
    </script>
</login-as-bar>
