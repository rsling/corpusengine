<header-menu-item role="presentation">
    <button type="button" 
            id="btn{opts.data.id}"
            onclick={onItemClick}
            class="button_reset relative {header_tt: opts.showTooltip}"
            data-tooltip={opts.showTooltip ? _(opts.data.labelId) : ""} >
        <i class='material-icons notranslate' aria-hidden="true">{opts.data.icon}</i>
        <span if={opts.data.active} class="activeIcon"></span>
        <label>{getLabel(opts.data)}</label>
    </button>
    <div if={opts.data.href} id={opts.data.href.replace('#','')} class="sr-only" aria-hidden="true"></div>

    <script>
        onItemClick(){
            isFun(this.opts.data.onClick) && this.opts.data.onClick()
            if(this.opts.data.href){
                window.location.href = this.opts.data.href
            }
        }
    </script>
</header-menu-item>


<header-menu class="header-menu">
    <ul id="menuList" class='right'>
        <li id={"header-menu-" + item.id} if={!showMobileMenu && item.inMenu && !item.hide} each={item in items}>
            <header-menu-item
                    data={item}
                    show-tooltip=1></header-menu-item>
        </li>
        <li><button type="button" 
                    id='menuDropdownButton'
                    data-target='menuDropdownList'
                    class='button_reset header_tt'
                    data-tooltip={_("moreOptions")}
                    aria-label={_("moreOptions")}>
                <i class='material-icons notranslate' aria-hidden="true">person_outline</i>
            </button>
        </li>
    </ul>

    <ul id='menuDropdownList' class='dropdown-content' aria-hidden="true">
        <li id={"header-menu-" + item.id} if={(showMobileMenu || !item.inMenu) && !item.hide} each={item in items}>
            <header-menu-item
                    data={item}></header-menu-item>
        </li>
    </ul>

    <script>
        const self = this
        require('./header-menu.scss')
        require('dialogs/profile-dialog/profile-dialog.tag')
        require('dialogs/help-dialog/help-dialog.tag')
        require('dialogs/settings-dialog/settings-dialog.tag')
        require('dialogs/feedback-dialog/feedback-dialog.tag')
        require('dialogs/login-as-dialog/login-as-dialog.tag')
        require('dialogs/ske-li-dialog/ske-li-dialog.tag')

        const {AppStore} = require('core/AppStore.js')
        const {Auth} = require('core/Auth.js')

        this.showMobileMenu = false
        this.tooltipClass = ".header_tt"
        this.mixin("tooltip-mixin")

        onProfileClick(){
            Dispatcher.trigger('openDialog', {
                id: "profile",
                tag: 'profile-dialog',
                //title: Auth.getSession().user.full_name,
                width: 700
            })
        }

        onLogoutClick(){
            Auth.logout()
        }

        onFeedbackClick(){
            Dispatcher.trigger('openDialog', {
                tag: 'feedback-dialog',
                title: _('fb.feedback'),
                buttons: [{
                    label: _("send"),
                    class: "sendFeedbackBtn btn-primary",
                    onClick: (dialog) => {
                        dialog.contentTag.refs.feedback.send()
                    }
                }]
            })
        }

        onHelpClick(){
            Dispatcher.trigger('openDialog', {
                tag: 'help-dialog',
                width: 950
            })
        }

        onLoginAsClick(){
            this.openLoginAsDialog()
        }

        onLoginAsHotkey(){
            // admin or already logged as in -> admin
            (Auth.isSuperUser() || Auth.getSession().emulated_user) && this.openLoginAsDialog()
        }

        onLogoutAsClick(){
            Auth.logoutAs()
        }

        onLocalAdminClick(){
             window.open(window.config.URL_RASPI + "#admin", "_blank")
        }

        onSkeAdminClick(){
             window.open(externalLink("globalAdministration"), "_blank")
        }

        onSettingsClick(evt){
            Dispatcher.trigger('openDialog', {
                tag: 'settings-dialog',
                fixedFooter: true
            })
        }

        onSkeLiClick(){
            Dispatcher.trigger("openDialog", {
                id: "skeLi",
                class: "shortLinkDialog",
                fixedFooter: true,
                title: _("shortlink"),
                tag: "ske-li-dialog"
            })
        }

        refreshMenu(){
            let isFullAccount = Auth.isFullAccount()
            let hasSkeLicence = Auth.hasSkeLicence()
            this.items = [{
                hide: !isFullAccount || (!AppStore.data.bgJobs.length && !Auth.isSuperUser()) || !hasSkeLicence,
                id: "bgjobs",
                labelId: "bgjobs",
                icon: "timelapse",
                inMenu: true,
                active: AppStore.data.bgJobsNotify,
                href: "#bgjobs"
            }, {
                hide: !isFullAccount || !window.config.URL_SKE_LI || !hasSkeLicence,
                id: "link",
                labelId: "shortlink",
                icon: "link",
                inMenu: true,
                onClick: this.onSkeLiClick
            }, {
                hide: !isFullAccount || window.config.NO_CA,
                id: "profile",
                labelId: "profile",
                icon: "person",
                inMenu: false,
                onClick: this.onProfileClick
            }, {
                hide: !window.permissions.my,
                id: "myske",
                labelId: "mySke",
                icon: "grade",
                inMenu: false,
                href: "#my"
            }, {
                id: "help",
                labelId: "hp.userGuideTitle",
                icon: "help_outline",
                inMenu: true,
                onClick: this.onHelpClick,
            }, {
                id: "feedback",
                labelId: "fb.feedback",
                icon: "feedback",
                inMenu: true,
                onClick: this.onFeedbackClick,
            }, {
                id: "settings",
                labelId: "settings",
                icon: "settings",
                onClick: this.onSettingsClick
            }, {
                hide: isFullAccount || window.config.NO_CA,
                id: "login",
                labelId: "logIn",
                icon: "group",
                href: window.config.URL_RASPI
            }, {
                hide: !Auth.isSiteLicenceAdmin(),
                id: "localAdmin",
                labelId: "localAdmin",
                icon: "domain",
                onClick: this.onLocalAdminClick
            }, {
                hide: !Auth.isSuperUser(),
                id: "skeAdmin",
                labelId: "skeAdmin",
                icon: "public",
                onClick: this.onSkeAdminClick
            }, {
                hide: !Auth.isLoggedAs(),
                id: "logoutAs",
                labelId: "logoutAs",
                icon: "group",
                onClick: this.onLogoutAsClick
            }, {
                hide: !Auth.isSuperUser(),
                id: "loginAs",
                labelId: "loginAs",
                icon: "group",
                onClick: this.onLoginAsClick
            }, {
                hide: !isFullAccount || window.config.NO_CA,
                id: "logout",
                labelId: "logout",
                icon: "exit_to_app",
                inMenu: false,
                onClick: this.onLogoutClick
            }]
        }
        this.refreshMenu()


        openLoginAsDialog(){
            Dispatcher.trigger('openDialog', {
                tag: 'login-as-dialog',
                title: _('loginAs'),
                small: true,
                class: "loginAsDialog"
            })
        }

        resize(){
            const vieportWidth = $(window).width()
            if(vieportWidth < 1050 && !this.showMobileMenu){
                this.showMobileMenu = true
                this.update()
            } if(vieportWidth >= 1051 && this.showMobileMenu){
                this.showMobileMenu = false
                this.update()
            }
        }
        window.addEventListener('resize', () => {
            this.resize()
        })

        this.on("update", this.refreshMenu)

        this.on('mount', () => {
            $(document).ready(() => {
                const dropdown = $('#menuDropdownButton', this.root);

                dropdown.dropdown({
                    alignment: 'right',
                    constrainWidth: false,
                    coverTrigger: false,
                    container: this.root,

                    onOpenEnd: () => {
                        const menu = document.getElementById('menuDropdownList');
                        if (menu) {
                        menu.removeAttribute('tabindex');
                        menu.querySelectorAll('[tabindex="-1"]').forEach(el => el.removeAttribute('tabindex'));
                        menu.addEventListener('keydown', handleMenuKeys);
                        }
                    },

                    onCloseEnd: () => {
                        const menu = document.getElementById('menuDropdownList');
                        if (menu) {
                        menu.setAttribute('aria-hidden', 'true');
                        menu.removeEventListener('keydown', handleMenuKeys);
                        }
                        dropdown[0].setAttribute('aria-expanded', 'false');
                        dropdown[0].focus();
                    },
                    });
                self.resize();
            });

            Dispatcher.on('AUTH_LOGIN', this.update);
            Dispatcher.on('BGJOBS_UPDATED', this.update);
            Dispatcher.on('LOGIN_AS', this.onLoginAsHotkey);
            });

        this.on("unmount", () => {
            Dispatcher.off("AUTH_LOGIN", this.update)
            Dispatcher.off("BGJOBS_UPDATED", this.update)
            Dispatcher.off("LOGIN_AS", this.onLoginAsHotkey)
        })

        function handleMenuKeys(e) {
            const menu = document.getElementById('menuDropdownList');
            const focusable = menu.querySelectorAll('button, a, [href], [tabindex]:not([tabindex="-1"])');
            const items = Array.from(focusable);
            const index = items.indexOf(document.activeElement);

            if (e.key === 'ArrowDown') {
                e.preventDefault();
                const next = items[(index + 1) % items.length];
                if (next) next.focus();
            }
            if (e.key === 'ArrowUp') {
                e.preventDefault();
                const prev = items[(index - 1 + items.length) % items.length];
                if (prev) prev.focus();
            }

            if (e.key === 'Escape') {
                const dropdownBtn = document.getElementById('menuDropdownButton');
                const instance = M.Dropdown.getInstance(dropdownBtn);
                instance.close();
                dropdownBtn.focus();
            }
        }
    </script>
</header-menu>
